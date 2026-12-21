package org.ivanvhs.dakanthem
import org.junit.Assert.*
import org.junit.Test
class AnthemHostContractTest {
 @Test fun contractIdIsVersioned(){assertEquals("dak-anthem.mobile.v1",AnthemHostContract.CONTRACT)}
 @Test fun onlyDeclaredCapabilitiesAreAccepted(){assertTrue(AnthemHostContract.validateCapability("system.session.status"));assertFalse(AnthemHostContract.validateCapability("shell.exec"));assertFalse(AnthemHostContract.validateCapability("*"))}
 @Test fun repositoryCapabilitiesAreExplicit(){assertTrue(AnthemHostContract.validateCapability("pytyliki.processor.snapshot"));assertTrue(AnthemHostContract.validateCapability("oplague.evidence.inspect"));assertTrue(AnthemHostContract.validateCapability("kaskad.expression.evaluate"))}
}
