package org.ivanvhs.ventusample.mobile

import org.json.JSONObject
import java.io.File

class NativeRenderer {
    external fun renderNative(style: String, bpm: Int, seed: Int, bars: Int, output: String): String
    companion object { init { System.loadLibrary("ventu_mobile_native") } }

    data class RenderResult(val file: File, val frames: Long, val sampleRate: Int, val peak: Double, val rms: Double, val seed: Int, val bpm: Int, val bars: Int)

    fun render(style: String, bpm: Int, seed: Int, bars: Int, destination: File): RenderResult {
        MobileRenderBounds.validate(bpm, seed, bars)
        val response = JSONObject(renderNative(style, bpm, seed, bars, destination.absolutePath))
        check(response.optBoolean("ok", false)) { response.optString("error", "Native render failed") }
        val file = File(response.getString("path"))
        check(file.isFile && file.length() > 44L) { "Native renderer did not produce a valid WAV file" }
        return RenderResult(file, response.getLong("frames"), response.getInt("sample_rate"), response.getDouble("peak"), response.getDouble("rms"), response.getInt("seed"), response.getInt("bpm"), response.getInt("bars"))
    }
}
