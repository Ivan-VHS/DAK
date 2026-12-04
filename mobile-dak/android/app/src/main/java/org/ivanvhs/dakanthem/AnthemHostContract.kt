package org.ivanvhs.dakanthem
data class AnthemCapability(val id:String,val granted:Boolean)
data class AnthemHostStatus(val connected:Boolean,val version:String?,val capabilities:List<AnthemCapability>)
object AnthemHostContract { const val CONTRACT="dak-anthem.mobile.v1"; val allowlisted=setOf("system.identity.read","system.session.status","pytyliki.processor.snapshot","oplague.evidence.inspect","ventusample.asset.render","kaskad.expression.evaluate","reaper.policy.evaluate"); fun validateCapability(id:String)=id in allowlisted }
