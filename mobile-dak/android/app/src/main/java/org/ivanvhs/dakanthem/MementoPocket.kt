package org.ivanvhs.dakanthem

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import org.json.JSONObject
import java.util.UUID

internal data class MementoRecord(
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
        0 -> "TASK"
        1 -> "MEMO"
        2 -> "ALERT"
        else -> "UNKNOWN"
    }

    fun statusLabel(): String = when (status) {
        0 -> "ACTIVE"
        1 -> "ARCHIVED"
        2 -> "CRYSTALLIZED"
        else -> "UNKNOWN"
    }
}

internal data class MementoPocketSnapshot(
    val revision: Long,
    val records: List<MementoRecord>
)

internal object MementoDraftValidation {
    fun error(title: String, body: String, dueHours: String): String? {
        val cleanTitle = title.trim()
        if (cleanTitle.isEmpty()) return "A title is required."
        if (cleanTitle.toByteArray(Charsets.UTF_8).size > 240) {
            return "Title exceeds the 240-byte RIFT limit."
        }
        if (body.toByteArray(Charsets.UTF_8).size > 2048) {
            return "Body exceeds the 2,048-byte RIFT limit."
        }
        if (containsForbiddenControl(cleanTitle) || containsForbiddenControl(body)) {
            return "Text contains an unsupported control character."
        }
        if (dueHours.isNotBlank()) {
            val hours = dueHours.toIntOrNull()
                ?: return "Deadline must be a whole number of hours."
            if (hours !in 1..8760) return "Deadline must be between 1 hour and 1 year."
        }
        return null
    }

    private fun containsForbiddenControl(value: String): Boolean =
        value.any { it.code < 0x20 && it != '\t' && it != '\n' && it != '\r' }
}

internal object NativeMementoPocket {
    init {
        System.loadLibrary("dak_anthem_native")
    }

    @Synchronized
    fun list(storagePath: String): MementoPocketSnapshot {
        val root = JSONObject(nativeList(storagePath))
        val array = root.getJSONArray("items")
        val records = buildList(array.length()) {
            for (index in 0 until array.length()) {
                val item = array.getJSONObject(index)
                add(
                    MementoRecord(
                        id = item.getString("id"),
                        title = item.getString("title"),
                        body = item.getString("body"),
                        type = item.getInt("type"),
                        status = item.getInt("status"),
                        priority = item.getInt("priority"),
                        createdMs = item.getLong("createdMs"),
                        updatedMs = item.getLong("updatedMs"),
                        dueEpochMs = item.getLong("dueEpochMs")
                    )
                )
            }
        }
        return MementoPocketSnapshot(root.getLong("revision"), records)
    }

    @Synchronized
    fun create(
        storagePath: String,
        title: String,
        body: String,
        type: Int,
        priority: Int,
        dueEpochMs: Long
    ) {
        val result = nativeCreate(
            storagePath,
            UUID.randomUUID().toString(),
            title.trim(),
            body,
            type,
            priority,
            dueEpochMs,
            System.currentTimeMillis()
        )
        check(result == 0) { "MEMENTO_CREATE_\${resultName(result)}" }
    }

    @Synchronized
    fun transition(storagePath: String, id: String, targetStatus: Int) {
        val result = nativeTransition(
            storagePath,
            id,
            targetStatus,
            System.currentTimeMillis()
        )
        check(result == 0) { "MEMENTO_TRANSITION_\${resultName(result)}" }
    }

    private fun resultName(code: Int): String = when (code) {
        1 -> "INVALID_ARGUMENT"
        2 -> "INVALID_RECORD"
        3 -> "DUPLICATE_ID"
        4 -> "NOT_FOUND"
        5 -> "LIMIT_REACHED"
        6 -> "INVALID_TRANSITION"
        7 -> "BUFFER_TOO_SMALL"
        8 -> "IO_ERROR"
        9 -> "CORRUPT_STORE"
        else -> "ERROR_\$code"
    }

    private external fun nativeList(storagePath: String): String
    private external fun nativeCreate(
        storagePath: String,
        id: String,
        title: String,
        body: String,
        type: Int,
        priority: Int,
        dueEpochMs: Long,
        nowMs: Long
    ): Int
    private external fun nativeTransition(
        storagePath: String,
        id: String,
        targetStatus: Int,
        nowMs: Long
    ): Int
}

@Composable
internal fun MementoPocketScreen(
    storagePath: String,
    modifier: Modifier = Modifier
) {
    var snapshot by remember { mutableStateOf(MementoPocketSnapshot(0L, emptyList())) }
    var title by remember { mutableStateOf("") }
    var body by remember { mutableStateOf("") }
    var dueHours by remember { mutableStateOf("") }
    var type by remember { mutableStateOf(0) }
    var priority by remember { mutableStateOf(5f) }
    var filter by remember { mutableStateOf(0) }
    var loading by remember { mutableStateOf(true) }
    var error by remember { mutableStateOf<String?>(null) }
    var refreshToken by remember { mutableStateOf(0) }
    var crystallizeTarget by remember { mutableStateOf<MementoRecord?>(null) }
    val scope = rememberCoroutineScope()

    LaunchedEffect(storagePath, refreshToken) {
        loading = true
        val result = runCatching {
            withContext(Dispatchers.IO) { NativeMementoPocket.list(storagePath) }
        }
        result.onSuccess {
            snapshot = it
            error = null
        }.onFailure {
            error = it.message ?: "MEMENTO_STORE_UNAVAILABLE"
        }
        loading = false
    }

    fun refresh() {
        refreshToken += 1
    }

    fun createRecord() {
        val validation = MementoDraftValidation.error(title, body, dueHours)
        if (validation != null) {
            error = validation
            return
        }
        val deadline = dueHours.toIntOrNull()?.let { hours ->
            System.currentTimeMillis() + hours.toLong() * 3_600_000L
        } ?: 0L
        scope.launch {
            loading = true
            val result = runCatching {
                withContext(Dispatchers.IO) {
                    NativeMementoPocket.create(
                        storagePath = storagePath,
                        title = title,
                        body = body,
                        type = type,
                        priority = priority.toInt(),
                        dueEpochMs = deadline
                    )
                }
            }
            result.onSuccess {
                title = ""
                body = ""
                dueHours = ""
                priority = 5f
                error = null
                refresh()
            }.onFailure {
                error = it.message ?: "MEMENTO_CREATE_FAILED"
            }
            loading = false
        }
    }

    fun transition(record: MementoRecord, target: Int) {
        scope.launch {
            loading = true
            val result = runCatching {
                withContext(Dispatchers.IO) {
                    NativeMementoPocket.transition(storagePath, record.id, target)
                }
            }
            result.onSuccess {
                error = null
                refresh()
            }.onFailure {
                error = it.message ?: "MEMENTO_TRANSITION_FAILED"
            }
            loading = false
        }
    }

    val visibleRecords = snapshot.records
        .filter { filter == 0 || it.status == filter - 1 }
        .sortedWith(compareByDescending<MementoRecord> { it.status == 0 }
            .thenByDescending { it.priority }
            .thenByDescending { it.updatedMs })

    Column(
        modifier = modifier.fillMaxWidth(),
        verticalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        Text(
            "MEMENTO POCKET · LOCAL RIFT / CAPSULE",
            color = Color(0xFFD3A45E),
            fontSize = 10.sp
        )
        Text(
            "\${snapshot.records.size} RECORDS · REVISION \${snapshot.revision} · PRIVATE APP STORAGE",
            color = Color(0xFF9A9DA5),
            fontSize = 9.sp
        )
        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            listOf("TASK", "MEMO", "ALERT").forEachIndexed { index, label ->
                FilterChip(
                    selected = type == index,
                    onClick = { type = index },
                    label = { Text(label, fontSize = 10.sp) }
                )
            }
        }
        OutlinedTextField(
            value = title,
            onValueChange = { title = it },
            label = { Text("Title") },
            singleLine = true,
            modifier = Modifier.fillMaxWidth()
        )
        OutlinedTextField(
            value = body,
            onValueChange = { body = it },
            label = { Text("Details / context") },
            minLines = 2,
            maxLines = 3,
            modifier = Modifier.fillMaxWidth()
        )
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(
                value = dueHours,
                onValueChange = { value -> dueHours = value.filter(Char::isDigit).take(4) },
                label = { Text("Due in hours") },
                placeholder = { Text("Optional") },
                singleLine = true,
                modifier = Modifier.weight(1f)
            )
            Column(modifier = Modifier.weight(1.3f)) {
                Text("PRIORITY \${priority.toInt()}/10", color = Color(0xFF9A9DA5), fontSize = 9.sp)
                Slider(
                    value = priority,
                    onValueChange = { priority = it },
                    valueRange = 0f..10f,
                    steps = 9
                )
            }
        }
        Button(
            onClick = { createRecord() },
            enabled = !loading,
            modifier = Modifier.fillMaxWidth()
        ) {
            Text(if (loading) "SAVING / LOADING…" else "SAVE TO LOCAL CAPSULE")
        }
        error?.let {
            Text(it, color = Color(0xFFD75B50), fontSize = 10.sp)
        }
        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            listOf("ALL", "ACTIVE", "ARCHIVED", "CRYSTALLIZED").forEachIndexed { index, label ->
                FilterChip(
                    selected = filter == index,
                    onClick = { filter = index },
                    label = { Text(label, fontSize = 9.sp) }
                )
            }
            Spacer(Modifier.weight(1f))
            TextButton(onClick = { refresh() }, enabled = !loading) {
                Text("REFRESH")
            }
        }
        LazyColumn(
            modifier = Modifier.weight(1f),
            verticalArrangement = Arrangement.spacedBy(7.dp)
        ) {
            items(visibleRecords, key = { it.id }) { record ->
                Card(
                    colors = CardDefaults.cardColors(
                        containerColor = MaterialTheme.colorScheme.surface
                    ),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Column(
                        modifier = Modifier.padding(11.dp),
                        verticalArrangement = Arrangement.spacedBy(5.dp)
                    ) {
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Text(
                                record.typeLabel(),
                                color = Color(0xFFD3A45E),
                                fontSize = 9.sp
                            )
                            Text(
                                "P\${record.priority}",
                                color = Color(0xFF9A9DA5),
                                fontSize = 9.sp
                            )
                            Text(
                                record.statusLabel(),
                                color = Color(0xFF9A9DA5),
                                fontSize = 9.sp
                            )
                        }
                        Text(record.title, color = Color.White, fontSize = 13.sp)
                        if (record.body.isNotBlank()) {
                            Text(record.body, color = Color(0xFFB7B9BF), fontSize = 11.sp)
                        }
                        if (record.dueEpochMs > 0L) {
                            Text(
                                "DUE · \${java.text.DateFormat.getDateTimeInstance().format(java.util.Date(record.dueEpochMs))}",
                                color = Color(0xFFD3A45E),
                                fontSize = 9.sp
                            )
                        }
                        if (record.status != 2) {
                            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                                if (record.status == 0) {
                                    OutlinedButton(
                                        onClick = { transition(record, 1) },
                                        enabled = !loading
                                    ) { Text("ARCHIVE", fontSize = 9.sp) }
                                } else {
                                    OutlinedButton(
                                        onClick = { transition(record, 0) },
                                        enabled = !loading
                                    ) { Text("RESTORE", fontSize = 9.sp) }
                                }
                                TextButton(
                                    onClick = { crystallizeTarget = record },
                                    enabled = !loading
                                ) { Text("CRYSTALLIZE", fontSize = 9.sp) }
                            }
                        }
                    }
                }
            }
            if (visibleRecords.isEmpty()) {
                item {
                    Text(
                        if (loading) "Loading local Capsule…" else "Nothing here yet. Create the first record.",
                        color = Color(0xFF9A9DA5),
                        fontSize = 11.sp,
                        modifier = Modifier.padding(12.dp)
                    )
                }
            }
        }
        Text(
            "OFFLINE · NO CLOUD SYNC · NO PUSH DELIVERY · CRYSTALLIZED RECORDS ARE TERMINAL",
            color = Color(0xFF777E89),
            fontSize = 8.sp
        )
    }

    crystallizeTarget?.let { record ->
        AlertDialog(
            onDismissRequest = { crystallizeTarget = null },
            title = { Text("Crystallize record?") },
            text = { Text("“\${record.title}” becomes read-only and cannot be restored through the normal lifecycle.") },
            confirmButton = {
                TextButton(onClick = {
                    crystallizeTarget = null
                    transition(record, 2)
                }) { Text("CRYSTALLIZE") }
            },
            dismissButton = {
                TextButton(onClick = { crystallizeTarget = null }) { Text("CANCEL") }
            }
        )
    }
}
