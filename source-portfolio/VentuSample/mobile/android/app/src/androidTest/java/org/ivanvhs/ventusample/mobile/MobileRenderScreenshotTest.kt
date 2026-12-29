package org.ivanvhs.ventusample.mobile

import android.content.Context
import android.content.Intent
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import androidx.test.uiautomator.By
import androidx.test.uiautomator.UiDevice
import androidx.test.uiautomator.Until
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import java.io.File

@RunWith(AndroidJUnit4::class)
class MobileRenderScreenshotTest {
 @Test fun captureRealNativeRenderScreen(){
  val instrumentation=InstrumentationRegistry.getInstrumentation(); val context:Context=instrumentation.targetContext
  val device=UiDevice.getInstance(instrumentation); context.startActivity(Intent(context,MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_CLEAR_TASK))
  assertTrue("Ventu mobile home did not appear",device.wait(Until.hasObject(By.text("RENDER SAMPLE")),20_000))
  val dir=File(context.getExternalFilesDir(null),"mobile-screenshots").apply{mkdirs()}
  assertTrue("Home screenshot could not be written",device.takeScreenshot(File(dir,"ventu-mobile-home.png")))
  device.findObject(By.text("RENDER SAMPLE")).click()
  assertTrue("Native offline render did not finish",device.wait(Until.hasObject(By.text("RENDER COMPLETE · PCM WAV READY")),120_000))
  assertTrue("Render receipt did not appear",device.wait(Until.hasObject(By.text("RENDER RECEIPT")),5_000))
  assertTrue("Completed render screenshot could not be written",device.takeScreenshot(File(dir,"ventu-mobile-render-complete.png")))
  val renderDir=File(context.filesDir,"renders");assertTrue("Native backend did not produce a WAV",renderDir.listFiles()?.any{it.extension=="wav"&&it.length()>44L}==true)
 }
}
