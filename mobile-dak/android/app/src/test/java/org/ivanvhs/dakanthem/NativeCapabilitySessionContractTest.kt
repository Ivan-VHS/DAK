package org.ivanvhs.dakanthem

import org.junit.Assert.assertTrue
import org.junit.Test

class NativeCapabilitySessionContractTest {
    @Test
    fun onlyDeclaredCapabilitiesCanBeRequested() {
        assertTrue(AnthemHostContract.validateCapability("system.identity.read"))
        assertTrue(AnthemHostContract.validateCapability("pytyliki.processor.snapshot"))
        assertTrue(!AnthemHostContract.validateCapability("system.shell.exec"))
        assertTrue(!AnthemHostContract.validateCapability("kernel.driver.install"))
    }
}
