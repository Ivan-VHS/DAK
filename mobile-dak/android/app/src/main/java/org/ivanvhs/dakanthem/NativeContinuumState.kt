package org.ivanvhs.dakanthem

import java.io.Closeable
import java.nio.ByteBuffer
import java.nio.ByteOrder

internal data class K3Evaluation(val exactValue: Long, val depth: Int)

internal data class VentuPreviewInfo(
    val token: Long,
    val generation: Long,
    val frameCount: Long,
    val sampleRateHz: Int,
    val channels: Int,
    val peak: Double,
    val rms: Double,
    val waveform: FloatArray
) {
    val durationSeconds: Double
        get() = frameCount.toDouble() / sampleRateHz.toDouble()
}

internal data class NativeContinuumSnapshot(
    val generation: Long,
    val sessionEpoch: Long,
    val processorStatus: Int,
    val processorValidFields: Int,
    val cpuLoadPermille: Int?,
    val logicalCpuCount: Int?,
    val memoryTotalBytes: Long?,
    val memoryAvailableBytes: Long?,
    val audioStatus: Int,
    val audioSampleRateHz: Int?,
    val audioChannels: Int?,
    val audioFrameCount: Long?,
    val audioPeak: Double?,
    val audioRms: Double?,
    val mathStatus: Int,
    val k3Depth: Int?,
    val k3CoefficientCount: Int?,
    val evidenceStatus: Int,
    val evidenceItemCount: Int?,
    val evidenceInspectedBytes: Long?,
    val policyStatus: Int,
    val policyDecision: Int?,
    val deviceStatus: Int,
    val displayWidthPx: Int?,
    val displayHeightPx: Int?,
    val densityDpi: Int?,
    val formFactor: Int,
    val maxExpandedK3Depth: Int,
    val gridColumns: Int,
    val renderComplexityPermille: Int,
    val targetFrameRateHz: Int,
    val lastEventSequence: Long
) {
    fun cpuSummary(): String = when (processorStatus) {
        PROVIDER_AVAILABLE -> buildString {
            append("PYTYLIKI · ")
            logicalCpuCount?.let { append(it).append(" LOGICAL CORES · ") }
            memoryTotalBytes?.let {
                append("RAM ").append(it / (1024L * 1024L)).append(" MiB · ")
            }
            cpuLoadPermille?.let {
                append("LOAD ").append(it / 10).append(".").append(it % 10).append("%")
            } ?: append("LOAD NOT REPORTED")
        }
        PROVIDER_STALE -> "CPU SNAPSHOT STALE"
        PROVIDER_UNAVAILABLE -> "CPU PROVIDER UNAVAILABLE"
        PROVIDER_FAILED -> "CPU PROVIDER ERROR"
        else -> "CPU PROVIDER NOT CONNECTED"
    }

    fun audioSummary(): String = when (audioStatus) {
        PROVIDER_AVAILABLE -> audioSampleRateHz?.let {
            "AUDIO " + it + " HZ · " + (audioChannels ?: "?") + " CH"
        } ?: "AUDIO PROVIDER CONNECTED"
        PROVIDER_STALE -> "AUDIO SNAPSHOT STALE"
        PROVIDER_UNAVAILABLE -> "AUDIO PROVIDER UNAVAILABLE"
        PROVIDER_FAILED -> "AUDIO PROVIDER ERROR"
        else -> "AUDIO PROVIDER NOT CONNECTED"
    }

    fun layoutLabel(): String = when (formFactor) {
        FORM_FACTOR_PHONE -> "PHONE"
        FORM_FACTOR_TABLET -> "TABLET"
        FORM_FACTOR_DESKTOP -> "DESKTOP"
        else -> "LAYOUT UNKNOWN"
    }

    companion object {
        const val PROVIDER_UNKNOWN = 0
        const val PROVIDER_AVAILABLE = 1
        const val PROVIDER_STALE = 2
        const val PROVIDER_UNAVAILABLE = 3
        const val PROVIDER_FAILED = 4

        const val FORM_FACTOR_UNKNOWN = 0
        const val FORM_FACTOR_PHONE = 1
        const val FORM_FACTOR_TABLET = 2
        const val FORM_FACTOR_DESKTOP = 3

        const val PROCESSOR_FIELD_CPU_LOAD = 1 shl 0
        const val PROCESSOR_FIELD_LOGICAL_CPUS = 1 shl 1
        const val PROCESSOR_FIELD_MEMORY = 1 shl 2
    }
}

/**
 * Owns the process-local native GlobalState store. A direct ByteBuffer view
 * pins one immutable snapshot until the finally block releases it.
 */
internal class NativeContinuumState(sessionEpoch: Long = 1L) : Closeable {
    private var handle: Long = 0L
    private val activeVentuPreviews = linkedMapOf<Long, Long>()
    private val offsets: IntArray

    init {
        handle = nativeCreateState(sessionEpoch)
        check(handle != 0L) { "DAK_CONTINUUM_STATE_CREATE_FAILED" }
        try {
            offsets = nativeLayoutOffsets()
                ?: throw IllegalStateException("DAK_CONTINUUM_LAYOUT_UNAVAILABLE")
            check(offsets.size == OFFSET_COUNT) { "DAK_CONTINUUM_LAYOUT_VERSION_MISMATCH" }
        } catch (failure: Throwable) {
            nativeDestroyState(handle)
            handle = 0L
            throw failure
        }
    }

    @Synchronized
    fun renderVentuPreview(
        style: Int = 1,
        bpm: Int = 93,
        bars: Int = 1,
        sampleRateHz: Int = 22050,
        seed: Int = 2500
    ): VentuPreviewInfo {
        check(handle != 0L) { "DAK_CONTINUUM_STATE_CLOSED" }

        activeVentuPreviews.toMap().forEach { (token, generation) ->
            nativeReleaseVentuPreview(handle, token, generation, System.nanoTime())
        }
        activeVentuPreviews.clear()

        val metadata = nativeRenderVentuPreview(
            handle, style, bpm, bars, sampleRateHz, seed, System.nanoTime()
        ) ?: throw IllegalStateException("DAK_CONTINUUM_VENTU_RENDER_FAILED")
        check(metadata.size == 5) { "DAK_CONTINUUM_VENTU_RESULT_ABI_MISMATCH" }

        val token = metadata[0]
        val generation = metadata[1]
        val frameCount = metadata[2]
        val rate = metadata[3].toInt()
        val channels = metadata[4].toInt()
        check(token != 0L && generation != 0L && frameCount > 0L &&
            rate in 22050..44100 && channels == 2) {
            nativeReleaseVentuPreview(handle, token, generation, System.nanoTime())
            throw IllegalStateException("DAK_CONTINUUM_VENTU_METADATA_INVALID")
        }

        activeVentuPreviews[token] = generation
        try {
            val levels = nativeVentuPreviewLevels(handle, token, generation)
                ?: throw IllegalStateException("DAK_CONTINUUM_VENTU_LEVELS_UNAVAILABLE")
            check(levels.size == 2) { "DAK_CONTINUUM_VENTU_LEVEL_ABI_MISMATCH" }
            val pinned = nativePinVentuPcm(handle, token, generation)
                ?: throw IllegalStateException("DAK_CONTINUUM_VENTU_PCM_PIN_FAILED")
            val waveform = try {
                val expectedBytes = frameCount * channels.toLong() * Float.SIZE_BYTES.toLong()
                check(expectedBytes == pinned.capacity().toLong()) {
                    "DAK_CONTINUUM_VENTU_PCM_SIZE_MISMATCH"
                }
                val pcm = pinned.asReadOnlyBuffer().order(ByteOrder.nativeOrder()).asFloatBuffer()
                val buckets = 512
                FloatArray(buckets) { bucket ->
                    val startFrame = bucket.toLong() * frameCount / buckets
                    val endFrame = maxOf(startFrame + 1L, (bucket + 1L) * frameCount / buckets)
                        .coerceAtMost(frameCount)
                    var maximum = 0.0f
                    var frame = startFrame
                    while (frame < endFrame) {
                        val base = (frame * channels).toInt()
                        maximum = maxOf(maximum, kotlin.math.abs(pcm.get(base)))
                        maximum = maxOf(maximum, kotlin.math.abs(pcm.get(base + 1)))
                        frame += 1L
                    }
                    maximum.coerceIn(0.0f, 1.0f)
                }
            } finally {
                nativeUnpinVentuPcm(handle, token, generation)
            }

            return VentuPreviewInfo(
                token = token,
                generation = generation,
                frameCount = frameCount,
                sampleRateHz = rate,
                channels = channels,
                peak = levels[0],
                rms = levels[1],
                waveform = waveform
            )
        } catch (failure: Throwable) {
            activeVentuPreviews.remove(token)
            nativeReleaseVentuPreview(handle, token, generation, System.nanoTime())
            throw failure
        }
    }

    @Synchronized
    fun renderVentuPreviewWithSnapshot(): Pair<VentuPreviewInfo, NativeContinuumSnapshot> {
        val preview = renderVentuPreview()
        return preview to snapshot()
    }

    @Synchronized
    fun releaseVentuPreview(preview: VentuPreviewInfo) {
        check(handle != 0L) { "DAK_CONTINUUM_STATE_CLOSED" }
        if (activeVentuPreviews.remove(preview.token) != null) {
            nativeReleaseVentuPreview(
                handle, preview.token, preview.generation, System.nanoTime()
            )
        }
    }

    fun evaluateReaperI64(expression: String, timestampNs: Long): Long {
        check(handle != 0L) { "DAK_CONTINUUM_STATE_CLOSED" }
        require(expression.isNotEmpty() && expression.toByteArray(Charsets.UTF_8).size <= 4096) {
            "REAPER_EXPRESSION_LENGTH_OUT_OF_RANGE"
        }
        return nativeEvaluateReaperI64(handle, expression, timestampNs)
    }

    fun evaluateK3Integer(canonicalWord: String, timestampNs: Long): K3Evaluation {
        check(handle != 0L) { "DAK_CONTINUUM_STATE_CLOSED" }
        require(canonicalWord.isNotEmpty() && canonicalWord.length < 64) {
            "K3_WORD_LENGTH_OUT_OF_RANGE"
        }
        val values = nativeEvaluateK3Integer(handle, canonicalWord, timestampNs)
            ?: throw IllegalStateException("DAK_CONTINUUM_K3_EVALUATION_FAILED")
        check(values.size == 2) { "DAK_CONTINUUM_K3_RESULT_ABI_MISMATCH" }
        return K3Evaluation(
            exactValue = values[0],
            depth = values[1].toInt()
        )
    }

    fun refreshProcessorSnapshot(sourceTimestampNs: Long) {
        check(handle != 0L) { "DAK_CONTINUUM_STATE_CLOSED" }
        val result = nativeRefreshProcessorSnapshot(handle, sourceTimestampNs)
        check(result == RESULT_OK) { "DAK_CONTINUUM_PROCESSOR_REFRESH_FAILED_" + result }
    }

    fun publishDeviceContext(
        widthPx: Int,
        heightPx: Int,
        densityDpi: Int,
        hardwareKeyboard: Boolean,
        pointingDevice: Boolean,
        externalDisplay: Boolean,
        batteryPercent: Int?,
        charging: Boolean,
        thermalState: Int?,
        reducedMotion: Boolean
    ) {
        check(handle != 0L) { "DAK_CONTINUUM_STATE_CLOSED" }
        val result = nativePublishDeviceContext(
            handle,
            widthPx,
            heightPx,
            densityDpi,
            hardwareKeyboard,
            pointingDevice,
            externalDisplay,
            batteryPercent ?: -1,
            charging,
            thermalState ?: -1,
            reducedMotion
        )
        check(result == RESULT_OK) { "DAK_CONTINUUM_DEVICE_CONTEXT_REJECTED_" + result }
    }

    fun snapshot(): NativeContinuumSnapshot {
        check(handle != 0L) { "DAK_CONTINUUM_STATE_CLOSED" }
        val pinned = nativeAcquireView(handle)
            ?: throw IllegalStateException("DAK_CONTINUUM_VIEW_UNAVAILABLE")
        try {
            val view = pinned.asReadOnlyBuffer().order(ByteOrder.nativeOrder())
            val size = view.getInt(offsets[OFFSET_STRUCT_SIZE])
            check(size == view.capacity()) { "DAK_CONTINUUM_ABI_SIZE_MISMATCH" }

            fun intAt(index: Int): Int = view.getInt(offsets[index])
            fun longAt(index: Int): Long = view.getLong(offsets[index])
            fun doubleAt(index: Int): Double = view.getDouble(offsets[index])

            val processorStatus = intAt(OFFSET_PROCESSOR_STATUS)
            val processorFields = intAt(OFFSET_PROCESSOR_VALID_FIELDS)
            val audioStatus = intAt(OFFSET_AUDIO_STATUS)
            val audioFields = intAt(OFFSET_AUDIO_VALID_FIELDS)
            val mathStatus = intAt(OFFSET_MATH_STATUS)
            val mathFields = intAt(OFFSET_MATH_VALID_FIELDS)
            val evidenceStatus = intAt(OFFSET_EVIDENCE_STATUS)
            val evidenceFields = intAt(OFFSET_EVIDENCE_VALID_FIELDS)
            val policyStatus = intAt(OFFSET_POLICY_STATUS)
            val deviceStatus = intAt(OFFSET_DEVICE_STATUS)
            val deviceFields = intAt(OFFSET_DEVICE_VALID_FIELDS)

            return NativeContinuumSnapshot(
                generation = longAt(OFFSET_GENERATION),
                sessionEpoch = longAt(OFFSET_SESSION_EPOCH),
                processorStatus = processorStatus,
                processorValidFields = processorFields,
                cpuLoadPermille = if (
                    processorStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE &&
                    (processorFields and NativeContinuumSnapshot.PROCESSOR_FIELD_CPU_LOAD) != 0
                ) intAt(OFFSET_CPU_LOAD_PERMILLE) else null,
                logicalCpuCount = if (
                    processorStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE &&
                    (processorFields and NativeContinuumSnapshot.PROCESSOR_FIELD_LOGICAL_CPUS) != 0
                ) intAt(OFFSET_LOGICAL_CPU_COUNT) else null,
                memoryTotalBytes = if (
                    processorStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE &&
                    (processorFields and NativeContinuumSnapshot.PROCESSOR_FIELD_MEMORY) != 0
                ) longAt(OFFSET_MEMORY_TOTAL_BYTES) else null,
                memoryAvailableBytes = if (
                    processorStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE &&
                    (processorFields and NativeContinuumSnapshot.PROCESSOR_FIELD_MEMORY) != 0
                ) longAt(OFFSET_MEMORY_AVAILABLE_BYTES) else null,
                audioStatus = audioStatus,
                audioSampleRateHz = if (
                    audioStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (audioFields and AUDIO_FIELD_FORMAT) != 0
                ) intAt(OFFSET_AUDIO_SAMPLE_RATE) else null,
                audioChannels = if (
                    audioStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (audioFields and AUDIO_FIELD_FORMAT) != 0
                ) intAt(OFFSET_AUDIO_CHANNELS) else null,
                audioFrameCount = if (
                    audioStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (audioFields and AUDIO_FIELD_POSITION) != 0
                ) longAt(OFFSET_AUDIO_FRAME_COUNT) else null,
                audioPeak = if (
                    audioStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (audioFields and AUDIO_FIELD_LEVELS) != 0
                ) doubleAt(OFFSET_AUDIO_PEAK) else null,
                audioRms = if (
                    audioStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (audioFields and AUDIO_FIELD_LEVELS) != 0
                ) doubleAt(OFFSET_AUDIO_RMS) else null,
                mathStatus = mathStatus,
                k3Depth = if (
                    mathStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (mathFields and MATH_FIELD_STRUCTURE) != 0
                ) intAt(OFFSET_MATH_DEPTH) else null,
                k3CoefficientCount = if (
                    mathStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (mathFields and MATH_FIELD_STRUCTURE) != 0
                ) intAt(OFFSET_MATH_COEFFICIENT_COUNT) else null,
                evidenceStatus = evidenceStatus,
                evidenceItemCount = if (
                    evidenceStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (evidenceFields and EVIDENCE_FIELD_COUNTS) != 0
                ) intAt(OFFSET_EVIDENCE_ITEM_COUNT) else null,
                evidenceInspectedBytes = if (
                    evidenceStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (evidenceFields and EVIDENCE_FIELD_COUNTS) != 0
                ) longAt(OFFSET_EVIDENCE_INSPECTED_BYTES) else null,
                policyStatus = policyStatus,
                policyDecision = if (policyStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE)
                    intAt(OFFSET_POLICY_DECISION) else null,
                deviceStatus = deviceStatus,
                displayWidthPx = if (
                    deviceStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (deviceFields and DEVICE_FIELD_DISPLAY) != 0
                ) intAt(OFFSET_DEVICE_WIDTH_PX) else null,
                displayHeightPx = if (
                    deviceStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (deviceFields and DEVICE_FIELD_DISPLAY) != 0
                ) intAt(OFFSET_DEVICE_HEIGHT_PX) else null,
                densityDpi = if (
                    deviceStatus == NativeContinuumSnapshot.PROVIDER_AVAILABLE && (deviceFields and DEVICE_FIELD_DENSITY) != 0
                ) intAt(OFFSET_DEVICE_DENSITY_DPI) else null,
                formFactor = intAt(OFFSET_FORM_FACTOR),
                maxExpandedK3Depth = intAt(OFFSET_MAX_K3_DEPTH),
                gridColumns = intAt(OFFSET_GRID_COLUMNS),
                renderComplexityPermille = intAt(OFFSET_RENDER_COMPLEXITY),
                targetFrameRateHz = intAt(OFFSET_RENDER_FRAME_RATE),
                lastEventSequence = longAt(OFFSET_LAST_EVENT_SEQUENCE)
            )
        } finally {
            nativeReleaseView(handle, pinned)
        }
    }

    @Synchronized
    override fun close() {
        val current = handle
        if (current != 0L) {
            activeVentuPreviews.toMap().forEach { (token, generation) ->
                nativeReleaseVentuPreview(current, token, generation, System.nanoTime())
            }
            activeVentuPreviews.clear()
            handle = 0L
            nativeDestroyState(current)
        }
    }

    private external fun nativeCreateState(sessionEpoch: Long): Long
    private external fun nativeDestroyState(handle: Long)
    private external fun nativeAcquireView(handle: Long): ByteBuffer?
    private external fun nativeReleaseView(handle: Long, buffer: ByteBuffer)
    private external fun nativeLayoutOffsets(): IntArray?
    private external fun nativeRefreshProcessorSnapshot(handle: Long, timestampNs: Long): Int
    private external fun nativeEvaluateK3Integer(handle: Long, canonicalWord: String, timestampNs: Long): LongArray?
    private external fun nativeEvaluateReaperI64(handle: Long, expression: String, timestampNs: Long): Long
    private external fun nativeRenderVentuPreview(
        handle: Long,
        style: Int,
        bpm: Int,
        bars: Int,
        sampleRateHz: Int,
        seed: Int,
        timestampNs: Long
    ): LongArray?
    private external fun nativeVentuPreviewLevels(handle: Long, token: Long, generation: Long): DoubleArray?
    private external fun nativePinVentuPcm(handle: Long, token: Long, generation: Long): ByteBuffer?
    private external fun nativeUnpinVentuPcm(handle: Long, token: Long, generation: Long)
    private external fun nativeReleaseVentuPreview(
        handle: Long,
        token: Long,
        generation: Long,
        timestampNs: Long
    )
    private external fun nativePublishDeviceContext(
        handle: Long,
        widthPx: Int,
        heightPx: Int,
        densityDpi: Int,
        hardwareKeyboard: Boolean,
        pointingDevice: Boolean,
        externalDisplay: Boolean,
        batteryPercent: Int,
        charging: Boolean,
        thermalState: Int,
        reducedMotion: Boolean
    ): Int

    companion object {
        init {
            System.loadLibrary("dak_anthem_native")
        }

        private const val RESULT_OK = 0
        private const val OFFSET_COUNT = 38

        private const val AUDIO_FIELD_FORMAT = 1 shl 0
        private const val AUDIO_FIELD_POSITION = 1 shl 1
        private const val AUDIO_FIELD_LEVELS = 1 shl 2
        private const val MATH_FIELD_STRUCTURE = 1 shl 1
        private const val EVIDENCE_FIELD_COUNTS = 1 shl 0
        private const val DEVICE_FIELD_DISPLAY = 1 shl 0
        private const val DEVICE_FIELD_DENSITY = 1 shl 1

        private const val OFFSET_STRUCT_SIZE = 0
        private const val OFFSET_GENERATION = 1
        private const val OFFSET_SESSION_EPOCH = 2
        private const val OFFSET_UPDATED_AT = 3
        private const val OFFSET_PROCESSOR_STATUS = 4
        private const val OFFSET_PROCESSOR_VALID_FIELDS = 5
        private const val OFFSET_CPU_LOAD_PERMILLE = 6
        private const val OFFSET_LOGICAL_CPU_COUNT = 7
        private const val OFFSET_MEMORY_TOTAL_BYTES = 8
        private const val OFFSET_MEMORY_AVAILABLE_BYTES = 9
        private const val OFFSET_AUDIO_STATUS = 10
        private const val OFFSET_AUDIO_VALID_FIELDS = 11
        private const val OFFSET_AUDIO_SAMPLE_RATE = 12
        private const val OFFSET_AUDIO_CHANNELS = 13
        private const val OFFSET_AUDIO_FRAME_COUNT = 14
        private const val OFFSET_AUDIO_PEAK = 15
        private const val OFFSET_AUDIO_RMS = 16
        private const val OFFSET_MATH_STATUS = 17
        private const val OFFSET_MATH_VALID_FIELDS = 18
        private const val OFFSET_MATH_DEPTH = 19
        private const val OFFSET_MATH_COEFFICIENT_COUNT = 20
        private const val OFFSET_EVIDENCE_STATUS = 21
        private const val OFFSET_EVIDENCE_VALID_FIELDS = 22
        private const val OFFSET_EVIDENCE_ITEM_COUNT = 23
        private const val OFFSET_EVIDENCE_INSPECTED_BYTES = 24
        private const val OFFSET_POLICY_STATUS = 25
        private const val OFFSET_POLICY_DECISION = 26
        private const val OFFSET_DEVICE_STATUS = 27
        private const val OFFSET_DEVICE_VALID_FIELDS = 28
        private const val OFFSET_DEVICE_WIDTH_PX = 29
        private const val OFFSET_DEVICE_HEIGHT_PX = 30
        private const val OFFSET_DEVICE_DENSITY_DPI = 31
        private const val OFFSET_FORM_FACTOR = 32
        private const val OFFSET_MAX_K3_DEPTH = 33
        private const val OFFSET_GRID_COLUMNS = 34
        private const val OFFSET_RENDER_COMPLEXITY = 35
        private const val OFFSET_RENDER_FRAME_RATE = 36
        private const val OFFSET_LAST_EVENT_SEQUENCE = 37
    }
}
