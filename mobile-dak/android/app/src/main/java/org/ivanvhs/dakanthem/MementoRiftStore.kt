package org.ivanvhs.dakanthem

import org.json.JSONArray
import org.json.JSONObject
import java.io.Closeable
import java.io.File
import java.util.UUID

internal data class MementoRiftRecord(
    val id: String,
    val title: String,
    val body: String,
    val type: Int,
    val status: Int,
    val priority: Int,
    val createdMs: Long,
    val updatedMs: Long,
    val dueEpochMs: Long
) {
    fun typeLabel(): String = when (type) {
        TYPE_TASK -> "TASK"
        TYPE_MEMO -> "MEMO"
        TYPE_ALERT -> "ALERT"
        else -> "UNKNOWN"
    }

    fun statusLabel(): String = when (status) {
        STATUS_ACTIVE -> "ACTIVE"
        STATUS_ARCHIVED -> "ARCHIVED"
        STATUS_CRYSTALLIZED -> "CRYSTALLIZED"
        else -> "UNKNOWN"
    }

    companion object {
        const val TYPE_TASK = 0
        const val TYPE_MEMO = 1
        const val TYPE_ALERT = 2
        const val STATUS_ACTIVE = 0
        const val STATUS_ARCHIVED = 1
        const val STATUS_CRYSTALLIZED = 2
    }
}

internal data class MementoRiftNotice(
    val id: String,
    val title: String,
    val dueEpochMs: Long,
    val remainingMs: Long,
    val overdue: Boolean,
    val urgency: Int
)

internal data class MementoRiftSnapshot(
    val revision: Long,
    val records: List<MementoRiftRecord>
)

/**
 * Mobile adapter for MEMENTO's versioned C11 RIFT and Capsule library.
 *
 * The Capsule is stored in Android's private files directory. Mutations use a
 * copy-validate-persist-publish sequence in native code, so failed writes do
 * not replace the process-local workspace. This class deliberately does not
 * create Android notifications or start background polling.
 */
internal class MementoRiftStore(file: File) : Closeable {
    private var handle: Long = nativeCreate(file.absolutePath)

    init {
        require(file.absolutePath.isNotBlank()) { "MEMENTO_CAPSULE_PATH_REQUIRED" }
        check(handle != 0L) { "MEMENTO_WORKSPACE_CREATE_FAILED" }
    }

    @Synchronized
    fun snapshot(query: String = ""): MementoRiftSnapshot {
        check(handle != 0L) { "MEMENTO_WORKSPACE_CLOSED" }
        require(query.toByteArray(Charsets.UTF_8).size <= MAX_QUERY_BYTES) {
            "MEMENTO_QUERY_TOO_LONG"
        }
        val json = JSONObject(requireNotNull(nativeSnapshot(handle, query)))
        val items = json.optJSONArray("items") ?: JSONArray()
        val records = buildList(items.length()) {
            for (index in 0 until items.length()) {
                val item = items.optJSONObject(index) ?: continue
                add(
                    MementoRiftRecord(
                        id = item.optString("id"),
                        title = item.optString("title"),
                        body = item.optString("body"),
                        type = item.optInt("type", -1),
                        status = item.optInt("status", -1),
                        priority = item.optInt("priority", 0),
                        createdMs = item.optLong("createdMs", 0L),
                        updatedMs = item.optLong("updatedMs", 0L),
                        dueEpochMs = item.optLong("dueEpochMs", 0L)
                    )
                )
            }
        }
        return MementoRiftSnapshot(
            revision = json.optLong("revision", 0L),
            records = records
        )
    }

    @Synchronized
    fun add(
        title: String,
        body: String,
        type: Int,
        priority: Int = 3,
        dueEpochMs: Long = 0L,
        createdMs: Long
    ): Long {
        check(handle != 0L) { "MEMENTO_WORKSPACE_CLOSED" }
        require(title.isNotBlank()) { "MEMENTO_TITLE_REQUIRED" }
        require(title.toByteArray(Charsets.UTF_8).size <= MAX_TITLE_BYTES) {
            "MEMENTO_TITLE_TOO_LONG"
        }
        require(body.toByteArray(Charsets.UTF_8).size <= MAX_BODY_BYTES) {
            "MEMENTO_BODY_TOO_LONG"
        }
        require(type in 0..2 && priority in 0..10) { "MEMENTO_RECORD_METADATA_INVALID" }
        require(createdMs >= 0L && dueEpochMs >= 0L) { "MEMENTO_RECORD_TIME_INVALID" }
        val id = "ant-" + UUID.randomUUID().toString()
        return nativeAdd(handle, id, title.trim(), body, type, priority, createdMs, dueEpochMs)
    }

    @Synchronized
    fun transition(id: String, targetStatus: Int, eventTimeMs: Long): Long {
        check(handle != 0L) { "MEMENTO_WORKSPACE_CLOSED" }
        require(id.isNotBlank() && id.toByteArray(Charsets.UTF_8).size < 129) {
            "MEMENTO_ID_INVALID"
        }
        require(targetStatus in 0..2 && eventTimeMs >= 0L) {
            "MEMENTO_TRANSITION_ARGUMENT_INVALID"
        }
        return nativeTransition(handle, id, targetStatus, eventTimeMs)
    }

    @Synchronized
    fun projectNotifications(nowMs: Long, horizonMs: Long): List<MementoRiftNotice> {
        check(handle != 0L) { "MEMENTO_WORKSPACE_CLOSED" }
        require(nowMs >= 0L && horizonMs >= 0L) { "MEMENTO_TIME_WINDOW_INVALID" }
        val values = JSONArray(requireNotNull(nativeNotifications(handle, nowMs, horizonMs)))
        return buildList(values.length()) {
            for (index in 0 until values.length()) {
                val item = values.optJSONObject(index) ?: continue
                add(
                    MementoRiftNotice(
                        id = item.optString("id"),
                        title = item.optString("title"),
                        dueEpochMs = item.optLong("dueEpochMs", 0L),
                        remainingMs = item.optLong("remainingMs", 0L),
                        overdue = item.optBoolean("overdue", false),
                        urgency = item.optInt("urgency", 0)
                    )
                )
            }
        }
    }

    @Synchronized
    override fun close() {
        val current = handle
        if (current != 0L) {
            handle = 0L
            nativeClose(current)
        }
    }

    private external fun nativeCreate(path: String): Long
    private external fun nativeClose(handle: Long)
    private external fun nativeSnapshot(handle: Long, query: String): String?
    private external fun nativeAdd(
        handle: Long,
        id: String,
        title: String,
        body: String,
        type: Int,
        priority: Int,
        createdMs: Long,
        dueEpochMs: Long
    ): Long
    private external fun nativeTransition(
        handle: Long,
        id: String,
        targetStatus: Int,
        eventTimeMs: Long
    ): Long
    private external fun nativeNotifications(
        handle: Long,
        nowMs: Long,
        horizonMs: Long
    ): String?

    companion object {
        init {
            System.loadLibrary("dak_anthem_native")
        }

        private const val MAX_QUERY_BYTES = 512
        private const val MAX_TITLE_BYTES = 240
        private const val MAX_BODY_BYTES = 2048
    }
}
