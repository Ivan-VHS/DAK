package org.ivanvhs.dakanthem

/**
 * JNI facade for the bounded native policy engine. The platform host must
 * authenticate its peer and obtain user consent before calling grant().
 * Access is serialized because the C11 policy record is intentionally
 * allocation-free and not internally synchronized.
 */
class NativeCapabilitySession(initialEpoch: Long) : AutoCloseable {
    private var handle: Long = nativeCreate(initialEpoch)

    init {
        require(initialEpoch > 0L) { "session epoch must be positive" }
        check(handle != 0L) { "native capability session initialization failed" }
    }

    @Synchronized
    fun grant(capability: String, expiresAtNs: Long = 0L, callLimit: Int = 0): Int {
        checkOpen()
        require(expiresAtNs >= 0L && callLimit >= 0)
        return nativeGrant(handle, capability, expiresAtNs, callLimit)
    }

    @Synchronized
    fun authorize(capability: String, requestEpoch: Long, nowNs: Long, payloadBytes: Long): Int {
        checkOpen()
        require(requestEpoch >= 0L && nowNs >= 0L && payloadBytes >= 0L)
        return nativeAuthorize(handle, capability, requestEpoch, nowNs, payloadBytes)
    }

    @Synchronized
    fun revokeAll(): Int {
        checkOpen()
        return nativeRevokeAll(handle)
    }

    @Synchronized
    override fun close() {
        if (handle != 0L) {
            nativeDestroy(handle)
            handle = 0L
        }
    }

    private fun checkOpen() {
        check(handle != 0L) { "capability session is closed" }
    }

    private external fun nativeCreate(epoch: Long): Long
    private external fun nativeGrant(handle: Long, capability: String, expiry: Long, limit: Int): Int
    private external fun nativeAuthorize(handle: Long, capability: String, epoch: Long, now: Long, bytes: Long): Int
    private external fun nativeRevokeAll(handle: Long): Int
    private external fun nativeDestroy(handle: Long)

    companion object {
        init { System.loadLibrary("dak_anthem_native") }
    }
}
