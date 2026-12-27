package org.ivanvhs.ventusample.mobile

import org.junit.Assert.assertThrows
import org.junit.Test

class NativeRendererBoundsTest {
 @Test fun rejectOutOfRangeMobileRenderBeforeNativeCall(){
  assertThrows(IllegalArgumentException::class.java){MobileRenderBounds.validate(40,1,1)}
  assertThrows(IllegalArgumentException::class.java){MobileRenderBounds.validate(90,1,16)}
  assertThrows(IllegalArgumentException::class.java){MobileRenderBounds.validate(90,-1,1)}
  MobileRenderBounds.validate(93,2500,4)
 }
}
