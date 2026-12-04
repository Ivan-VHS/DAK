package org.ivanvhs.dakanthem

import org.junit.Assert.assertEquals
import org.junit.Test

class ChronoSynapseSensorSessionTest {
    @Test
    fun motionMagnitudeIsQuantizedIntoQ15Bounds() {
        assertEquals(0, ChronoSynapseSensorSession.magnitudeToQ15(0.0, 10.0))
        assertEquals(16384, ChronoSynapseSensorSession.magnitudeToQ15(5.0, 10.0))
        assertEquals(32768, ChronoSynapseSensorSession.magnitudeToQ15(10.0, 10.0))
        assertEquals(32768, ChronoSynapseSensorSession.magnitudeToQ15(20.0, 10.0))
    }

    @Test
    fun invalidMagnitudeAndScaleFailClosed() {
        assertEquals(0, ChronoSynapseSensorSession.magnitudeToQ15(Double.NaN, 10.0))
        assertEquals(0, ChronoSynapseSensorSession.magnitudeToQ15(2.0, Double.POSITIVE_INFINITY))
        assertEquals(0, ChronoSynapseSensorSession.magnitudeToQ15(2.0, 0.0))
    }
}
