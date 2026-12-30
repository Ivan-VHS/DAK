package org.ivanvhs.ventusample.mobile

object MobileRenderBounds {
    fun validate(bpm: Int, seed: Int, bars: Int) {
        require(bpm in 60..190) { "Tempo must be 60–190 BPM" }
        require(bars in 1..8) { "Mobile render is limited to 1–8 bars per job" }
        require(seed >= 0) { "Seed must be non-negative" }
    }
}
