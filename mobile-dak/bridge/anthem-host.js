(function(root){"use strict";
const VERSION="1.0.0",MAX=16384,KEY="DAKAnthemHost";
const allowed=new Set(["system.identity.read","system.session.status","pytyliki.processor.snapshot","oplague.evidence.inspect","ventusample.asset.render","kaskad.expression.evaluate","reaper.policy.evaluate"]);
function host(){const h=root&&root[KEY];return h&&typeof h.invoke==="function"?h:null}
function state(){const h=host();return Object.freeze({bridgeVersion:VERSION,connected:!!h,hostVersion:h&&typeof h.version==="string"?h.version:null,mode:h?"native-host":"browser-preview",capabilities:h&&Array.isArray(h.capabilities)?h.capabilities.filter(x=>allowed.has(x)):[]})}
async function invoke(capability,args){if(!allowed.has(capability))throw Error("CAPABILITY_NOT_IN_CONTRACT");const h=host();if(!h)throw Error("NATIVE_HOST_UNAVAILABLE");if(!Array.isArray(h.capabilities)||!h.capabilities.includes(capability))throw Error("CAPABILITY_NOT_GRANTED");const payload=args==null?{}:args;if(typeof payload!=="object"||Array.isArray(payload))throw TypeError("ARGS_MUST_BE_OBJECT");if(new TextEncoder().encode(JSON.stringify(payload)).length>MAX)throw RangeError("ARGS_TOO_LARGE");const result=await h.invoke({contract:"dak-anthem.mobile.v1",capability,args:payload});if(!result||typeof result!=="object"||typeof result.ok!=="boolean")throw Error("INVALID_HOST_RESPONSE");return result}
root.DAKAnthemBridge=Object.freeze({version:VERSION,state,invoke});
})(typeof window!=="undefined"?window:globalThis);
