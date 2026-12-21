package org.ivanvhs.dakanthem

import android.content.Context
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.os.Handler
import android.os.HandlerThread
import java.io.Closeable
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicLong
import kotlin.math.sqrt

internal data class ChronoSynapseSnapshot(
    val active: Boolean,
    val accelerometerSamples: Long,
    val gyroscopeSamples: Long,
    val accelerationMagnitudeQ15: Int,
    val angularVelocityMagnitudeQ15: Int,
    val latestTimestampNs: Long
) {
    companion object {
        fun inactive() = ChronoSynapseSnapshot(
            active = false,
            accelerometerSamples = 0L,
            gyroscopeSamples = 0L,
            accelerationMagnitudeQ15 = 0,
            angularVelocityMagnitudeQ15 = 0,
            latestTimestampNs = 0L
        )
    }
}

/**
 * Explicitly started, foreground-scoped Android motion metadata collector.
 *
 * It stores only bounded magnitude features and monotonic timestamps in fixed
 * arrays. It never records orientation vectors, key data, touch contents,
 * coordinates, location, audio, or durable state. Android owns SensorEvent
 * delivery; this class does not allocate collections or objects per callback.
 */
internal class ChronoSynapseSensorSession(context: Context) :
    SensorEventListener,
    Closeable {

    private val sensorManager =
        context.applicationContext.getSystemService(Context.SENSOR_SERVICE) as SensorManager
    private val accelerometer = sensorManager.getDefaultSensor(Sensor.TYPE_ACCELEROMETER)
    private val gyroscope = sensorManager.getDefaultSensor(Sensor.TYPE_GYROSCOPE)
    private val active = AtomicBoolean(false)
    private val accelerometerSamples = AtomicLong(0L)
    private val gyroscopeSamples = AtomicLong(0L)

    private val timestampsNs = LongArray(RING_CAPACITY)
    private val magnitudesQ15 = IntArray(RING_CAPACITY)
    private val sourceKinds = ByteArray(RING_CAPACITY)
    private var writeIndex = 0
    private var handlerThread: HandlerThread? = null

    @Volatile
    private var accelerationMagnitudeQ15 = 0

    @Volatile
    private var angularVelocityMagnitudeQ15 = 0

    @Volatile
    private var latestTimestampNs = 0L

    @Synchronized
    fun start(): Boolean {
        if (active.get()) return true
        val accelerationSensor = accelerometer ?: return false
        val rotationSensor = gyroscope ?: return false

        val thread = HandlerThread("dak-chrono-synapse-sensors")
        thread.start()
        val handler = Handler(thread.looper)
        active.set(true)

        val accelerationRegistered = sensorManager.registerListener(
            this, accelerationSensor, SAMPLE_PERIOD_US, handler
        )
        val rotationRegistered = sensorManager.registerListener(
            this, rotationSensor, SAMPLE_PERIOD_US, handler
        )

        if (!accelerationRegistered || !rotationRegistered) {
            active.set(false)
            sensorManager.unregisterListener(this)
            thread.quitSafely()
            clearSessionData()
            return false
        }

        handlerThread = thread
        return true
    }

    @Synchronized
    fun stop() {
        if (!active.getAndSet(false)) return
        sensorManager.unregisterListener(this)
        handlerThread?.quitSafely()
        handlerThread = null
        clearSessionData()
    }

    fun snapshot(): ChronoSynapseSnapshot = ChronoSynapseSnapshot(
        active = active.get(),
        accelerometerSamples = accelerometerSamples.get(),
        gyroscopeSamples = gyroscopeSamples.get(),
        accelerationMagnitudeQ15 = accelerationMagnitudeQ15,
        angularVelocityMagnitudeQ15 = angularVelocityMagnitudeQ15,
        latestTimestampNs = latestTimestampNs
    )

    @Synchronized
    override fun onSensorChanged(event: SensorEvent) {
        if (!active.get() || event.values.size < 3) return

        val x = event.values[0]
        val y = event.values[1]
        val z = event.values[2]
        if (!x.isFinite() || !y.isFinite() || !z.isFinite()) return

        val magnitude = sqrt(
            x.toDouble() * x.toDouble() +
                y.toDouble() * y.toDouble() +
                z.toDouble() * z.toDouble()
        )

        val slot = writeIndex and RING_MASK
        timestampsNs[slot] = event.timestamp
        latestTimestampNs = event.timestamp

        when (event.sensor.type) {
            Sensor.TYPE_ACCELEROMETER -> {
                val value = magnitudeToQ15(magnitude, ACCELERATION_FULL_SCALE)
                magnitudesQ15[slot] = value
                sourceKinds[slot] = SOURCE_ACCELEROMETER
                accelerationMagnitudeQ15 = value
                accelerometerSamples.incrementAndGet()
            }
            Sensor.TYPE_GYROSCOPE -> {
                val value = magnitudeToQ15(magnitude, ANGULAR_VELOCITY_FULL_SCALE)
                magnitudesQ15[slot] = value
                sourceKinds[slot] = SOURCE_GYROSCOPE
                angularVelocityMagnitudeQ15 = value
                gyroscopeSamples.incrementAndGet()
            }
            else -> return
        }

        writeIndex += 1
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) = Unit

    override fun close() {
        stop()
    }

    private fun clearSessionData() {
        timestampsNs.fill(0L)
        magnitudesQ15.fill(0)
        sourceKinds.fill(0)
        writeIndex = 0
        accelerometerSamples.set(0L)
        gyroscopeSamples.set(0L)
        accelerationMagnitudeQ15 = 0
        angularVelocityMagnitudeQ15 = 0
        latestTimestampNs = 0L
    }

    companion object {
        private const val RING_CAPACITY = 128
        private const val RING_MASK = RING_CAPACITY - 1
        private const val SAMPLE_PERIOD_US = 4_167
        private const val ACCELERATION_FULL_SCALE = 39.2266
        private const val ANGULAR_VELOCITY_FULL_SCALE = 34.9066
        private const val SOURCE_ACCELEROMETER: Byte = 1
        private const val SOURCE_GYROSCOPE: Byte = 2

        internal fun magnitudeToQ15(magnitude: Double, fullScale: Double): Int {
            if (!magnitude.isFinite() || !fullScale.isFinite() || fullScale <= 0.0) return 0
            val normalized = (magnitude / fullScale).coerceIn(0.0, 1.0)
            return (normalized * 32768.0).toInt().coerceIn(0, 32768)
        }
    }
}
