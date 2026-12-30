package org.ivanvhs.dakanthem

import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.res.Configuration
import android.hardware.display.DisplayManager
import android.os.BatteryManager
import android.os.Build
import android.os.Bundle
import android.os.PowerManager
import android.os.SystemClock
import android.provider.Settings
import android.view.InputDevice
import java.util.concurrent.Executors
import java.io.File
import java.util.Date
import java.text.DateFormat
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalUriHandler
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import org.json.JSONObject

private val Graphite = Color(0xFF050505)
private val Panel = Color(0xFF141414)
private val Signal = Color(0xFFD7FF00)
private val Amber = Color(0xFFD7FF00)
private val Muted = Color(0xFFA0A0A0)

private data class Module(val title: String, val status: String, val detail: String, val url: String? = null)
private val modules = listOf(
    Module("НАСТРОЙКИ", "ЛОКАЛЬНЫЕ ПАРАМЕТРЫ", "Персонализация мобильной оболочки Duck Anthem. Сетевые переключатели, аккаунты и аппаратные действия остаются закрыты до подключения нативного host-провайдера."),
    Module("О СИСТЕМЕ", "DAK ANTHEM 0.3.0 PREVIEW", "Нативный Android companion для Duck. Это не Android ROM и не мобильная kernel session. Устройство и батарея публикуются только через Android API; архитектура Duck kernel здесь не подменяется сведениями о телефоне."),
    Module("COMMAND", "HOST DISCONNECTED", "Command routing is unavailable until the trusted DAK host is installed and grants a scoped capability. No shell is exposed by this preview."),
    Module("ARCHIVE", "LOCAL SHELL", "Archive navigation is prepared. File access will use Android's user-selected document picker and scoped URI permissions."),
    Module("SIGNAL", "NO SERVICE", "Radio, network and messaging telemetry are not exposed by this preview. No sensor or radio state is fabricated."),
    Module("EVIDENCE", "READ-ONLY CONTRACT", "Evidence inspection will accept user-selected sources and preserve origin, timestamp, hash and uncertainty. Driver installation is not supported."),
    Module("TERMINAL", "EXECUTION DISABLED", "There is no arbitrary command execution, root shell or privileged terminal in the mobile companion."),
    Module("FIELD NOTES", "SESSION-LOCAL", "Notes remain in this screen's memory and are cleared when the process is recreated. Export and encrypted persistence require a later consent flow."),
    Module("ARSENAL", "CATALOG ONLY", "This module will list verified, signed and compatible packages. No installation or update action is enabled in this scaffold."),
    Module("SETTINGS", "CAPABILITY CONTROL", "Native host: not connected. No network, location, microphone or device-admin permissions are requested by this shell."),
    Module("INSTALL CENTER", "OS SELECTOR PREVIEW", "Review DAK ANTHEM, the installed Android system and recovery options. Selection is local to this app; the native boot manager and device-specific installer are not connected."),
    Module("K3 WORKBENCH", "BOUNDED NATIVE ENGINE", "Evaluate canonical K3 integer notation using the deterministic signed-int64 native core. The broader arbitrary-precision mathematical corpus remains in Kaskad."),
    Module("REAPER EVALUATOR", "VERIFIED I64 SUBSET", "Evaluate pure signed-i64 arithmetic expressions through Reaper's C17 lexer, parser, typed IR verifier and checked executor. This is not general .rpr program execution."),
    Module("VENTU PREVIEW", "NATIVE OFFLINE DSP", "Generate a bounded deterministic stereo PCM preview with VentuSample's native C++20 engine. PCM remains in native storage; this workbench draws a downsampled waveform and does not claim a real-time DAW or live audio host.", "https://github.com/Ivan-VHS/VentuSample"),
    Module("PYTYLIKI WORKBENCH", "READ-ONLY HOST SNAPSHOT", "Pytyliki currently supplies logical CPU topology and memory totals through its public C API. Benchmark plans, utilization sampling and temperature readings are not part of this mobile adapter.", "https://github.com/Ivan-VHS/Pytyliki"),
    Module("OPLAGUE INSPECTOR", "READ-ONLY IMPORT PENDING", "OPlague owns device inventory and driver lifecycle. DAK accepts only a typed read-only evidence summary today; the Android content importer, package signature verification and all device-changing operations remain disabled.", "https://github.com/Ivan-VHS/OPlague"),
    Module("KASKAD WORKBENCH", "BOUNDED K3 INT64", "Evaluate canonical K3 integer notation with exact signed-int64 arithmetic. Full arbitrary-precision research, proof records and claim review remain in the Kaskad project.", "https://github.com/Ivan-VHS/Kaskad"),
    Module("MEMENTO POCKET", "NATIVE RIFT + CAPSULE", "Create tasks, memos and alerts in the Android app-private directory using MEMENTO's upstream C11 RIFT and Capsule implementation. Records persist locally; there is no cloud sync or push delivery."),
    Module("YNIFED DECISIONS", "CANONICAL WORKSPACE LINK", "Open Ynifed's authoritative decision and evidence workspace. DAK does not duplicate the decision database or pretend the current project catalogue preview is a full mobile Workbench.", "https://github.com/Ivan-VHS/Ynifed"),
    Module("SAM / GATEHOUSE", "POLICY REFERENCE ONLY", "Review the canonical merge-policy project. This mobile surface does not connect to GitHub checks, request auto-merge, merge pull requests or modify repository protection.", "https://github.com/Ivan-VHS/SAM"),
    Module("KUNGEN HANDBOOK", "READ-ONLY CURRICULUM", "Open the published Kungen Handbook for its curriculum, technique references and learning paths. DAK does not fork or silently edit the canonical curriculum.", "https://ivan-vhs.github.io/Kungen/"),
    Module("ARRIVAL SUITE", "PWA WORKSPACE · NATIVE ADAPTER PENDING", "Thirteen local-first hospitality workbenches: properties, bookings, guest registration, host review, house rules, fee estimates, key handoff, guest notes, guidebook, checkout, turnover, channel registry and insights. Interactive persistence is currently in the DAK ANTHEM PWA; cloud, payments, biometric identity, statutory reporting and smart-lock execution are not connected."),
    Module("DVIZ", "PWA WORKSPACE · LOCAL COMMUNITY DATA", "Eighteen activity categories for city play, flashmobs, performance, public art and meetups. Create invitations, confirm meaning with DVIZ ECHO and record local support or participation. Interactive experience is currently in the DAK ANTHEM PWA; cross-device community sync and camera AR are not connected.")
)

class MainActivity : ComponentActivity() {
    private var continuum: NativeContinuumState? = null
    private var mementoStore: MementoRiftStore? = null
    private var mementoOpenError by mutableStateOf<String?>(null)
    private var currentSnapshot by mutableStateOf<NativeContinuumSnapshot?>(null)
    private var chronoSession: ChronoSynapseSensorSession? = null
    private val ventuRenderExecutor = Executors.newSingleThreadExecutor { task ->
        Thread(task, "dak-anthem-ventu-render").apply { isDaemon = true }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        continuum = NativeContinuumState(sessionEpoch = System.currentTimeMillis().coerceAtLeast(1L))
        val mementoOpen = runCatching { MementoRiftStore(File(filesDir, "memento-capsule.rift")) }
        mementoStore = mementoOpen.getOrNull()
        mementoOpenError = mementoOpen.exceptionOrNull()?.message
        publishNativeDeviceContext()
        requireNotNull(continuum).refreshProcessorSnapshot(SystemClock.elapsedRealtimeNanos())
        val state = requireNotNull(continuum)
        currentSnapshot = state.snapshot()
        val catalogueModules = loadMobileCatalogModules()
        setContent {
            val snapshot = currentSnapshot
            if (snapshot != null) {
                AnthemHome(
                    initialSnapshot = snapshot,
                    catalogModules = catalogueModules,
                    mementoStore = mementoStore,
                    mementoOpenError = mementoOpenError,
                    onK3Evaluate = { word ->
                        val evaluation = state.evaluateK3Integer(word, SystemClock.elapsedRealtimeNanos())
                        evaluation to state.snapshot()
                    },
                    onReaperEvaluate = { expression ->
                        val value = state.evaluateReaperI64(expression, SystemClock.elapsedRealtimeNanos())
                        value to state.snapshot()
                    },
                    onVentuRender = { complete ->
                        ventuRenderExecutor.execute {
                            val result = runCatching { state.renderVentuPreviewWithSnapshot() }
                            runOnUiThread {
                                if (!isFinishing && !isDestroyed) {
                                    complete(result)
                                }
                            }
                        }
                    },
                    onChronoStart = { chronoSession?.start() == true },
                    onChronoStop = { chronoSession?.stop() },
                    onChronoSnapshot = {
                        chronoSession?.snapshot() ?: ChronoSynapseSnapshot.inactive()
                    }
                )
            }
        }
    }

    override fun onResume() {
        super.onResume()
        val state = continuum ?: return
        publishNativeDeviceContext()
        state.refreshProcessorSnapshot(SystemClock.elapsedRealtimeNanos())
        currentSnapshot = state.snapshot()
    }

    private fun loadMobileCatalogModules(): List<Module> = runCatching {
        val json = assets.open("mobile-app-catalog.v1.json")
            .bufferedReader()
            .use { it.readText() }
        val catalog = JSONObject(json)
        check(catalog.optString("contract") == "dak-anthem.mobile-catalog.v1") {
            "Unsupported DAK ANTHEM mobile catalogue contract"
        }

        val result = mutableListOf<Module>()

        fun appendTextList(target: MutableList<String>, item: JSONObject, key: String, heading: String) {
            val values = item.optJSONArray(key) ?: return
            if (values.length() == 0) return
            target += ""
            target += heading
            for (index in 0 until values.length()) {
                target += "• ${values.optString(index)}"
            }
        }

        fun appendEntries(arrayName: String, isRepository: Boolean) {
            val entries = catalog.optJSONArray(arrayName) ?: return
            for (index in 0 until entries.length()) {
                val item = entries.optJSONObject(index) ?: continue
                val title = item.optString("name").ifBlank { item.optString("id") }
                val status = item.optString("mobileStatusLabel")
                    .ifBlank { item.optString("status") }
                    .ifBlank { "CATALOGUE ENTRY" }
                val details = mutableListOf<String>()
                item.optString("summary").takeIf(String::isNotBlank)?.let(details::add)
                item.optString("detail").takeIf(String::isNotBlank)?.let(details::add)
                if (isRepository) {
                    item.optString("domain").takeIf(String::isNotBlank)?.let {
                        details += "DOMAIN: $it"
                    }
                }
                appendTextList(details, item, "mobileFeatures", "AVAILABLE ON MOBILE")
                appendTextList(details, item, "limitations", "CURRENT LIMITS")
                appendTextList(details, item, "plannedScopes", "PLANNED MOBILE SCOPE")
                appendTextList(details, item, "integrationPlan", "ANDROID PORT PLAN")
                val adapters = item.optJSONArray("adapterStatuses")
                if (adapters != null && adapters.length() > 0) {
                    details += ""
                    details += "ADAPTER STATUS"
                    for (adapterIndex in 0 until adapters.length()) {
                        val adapter = adapters.optJSONObject(adapterIndex) ?: continue
                        details += "• ${adapter.optString("id")}: ${adapter.optString("status")}"
                    }
                }
                item.optString("repository").takeIf(String::isNotBlank)?.let {
                    details += ""
                    details += "SOURCE: $it"
                }
                result += Module(title, status, details.joinToString("\n"))
            }
        }

        appendEntries("builtInApps", false)
        appendEntries("repositoryWorkbenches", true)
        appendEntries("internalProjects", true)
        appendEntries("platformModules", false)
        result
    }.getOrElse { failure ->
        listOf(
            Module(
                "APP CATALOGUE",
                "UNAVAILABLE",
                "The bundled DAK ANTHEM mobile catalogue could not be read. ${failure.message ?: "Unknown catalogue error"}"
            )
        )
    }

    private fun publishNativeDeviceContext() {
        val metrics = resources.displayMetrics
        val displayManager = getSystemService(Context.DISPLAY_SERVICE) as DisplayManager
        val keyboard = resources.configuration.keyboard == Configuration.KEYBOARD_QWERTY
        val pointer = InputDevice.getDeviceIds().any { id ->
            val device = InputDevice.getDevice(id)
            device != null && (device.sources and InputDevice.SOURCE_MOUSE) == InputDevice.SOURCE_MOUSE
        }
        val externalDisplay = displayManager.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION).isNotEmpty()

        val batteryManager = getSystemService(Context.BATTERY_SERVICE) as BatteryManager
        val batteryLevel = batteryManager.getIntProperty(BatteryManager.BATTERY_PROPERTY_CAPACITY)
            .takeIf { it in 0..100 }
        val batteryIntent = registerReceiver(null, IntentFilter(Intent.ACTION_BATTERY_CHANGED))
        val batteryStatus = batteryIntent?.getIntExtra(BatteryManager.EXTRA_STATUS, -1) ?: -1
        val charging = batteryStatus == BatteryManager.BATTERY_STATUS_CHARGING ||
            batteryStatus == BatteryManager.BATTERY_STATUS_FULL

        val thermal = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            val power = getSystemService(Context.POWER_SERVICE) as PowerManager
            when (power.currentThermalStatus) {
                PowerManager.THERMAL_STATUS_NONE -> 1
                PowerManager.THERMAL_STATUS_LIGHT -> 2
                PowerManager.THERMAL_STATUS_MODERATE -> 3
                PowerManager.THERMAL_STATUS_SEVERE -> 4
                PowerManager.THERMAL_STATUS_CRITICAL -> 5
                PowerManager.THERMAL_STATUS_EMERGENCY -> 5
                PowerManager.THERMAL_STATUS_SHUTDOWN -> 6
                else -> null
            }
        } else null

        val reduceMotion = runCatching {
            Settings.Global.getFloat(
                contentResolver,
                Settings.Global.TRANSITION_ANIMATION_SCALE,
                1f
            ) == 0f
        }.getOrDefault(false)

        requireNotNull(continuum).publishDeviceContext(
            widthPx = metrics.widthPixels.coerceAtLeast(1),
            heightPx = metrics.heightPixels.coerceAtLeast(1),
            densityDpi = metrics.densityDpi.coerceAtLeast(40),
            hardwareKeyboard = keyboard,
            pointingDevice = pointer,
            externalDisplay = externalDisplay,
            batteryPercent = batteryLevel,
            charging = charging,
            thermalState = thermal,
            reducedMotion = reduceMotion
        )
    }

    override fun onStop() {
        chronoSession?.stop()
        super.onStop()
    }

    override fun onDestroy() {
        ventuRenderExecutor.shutdown()
        mementoStore?.close()
        mementoStore = null
        continuum?.close()
        continuum = null
        super.onDestroy()
    }
}

@Composable
private fun AnthemHome(
    initialSnapshot: NativeContinuumSnapshot,
    catalogModules: List<Module>,
    mementoStore: MementoRiftStore?,
    mementoOpenError: String?,
    onK3Evaluate: (String) -> Pair<K3Evaluation, NativeContinuumSnapshot>,
    onReaperEvaluate: (String) -> Pair<Long, NativeContinuumSnapshot>,
    onVentuRender: ((Result<Pair<VentuPreviewInfo, NativeContinuumSnapshot>>) -> Unit) -> Unit,
    onChronoStart: () -> Boolean,
    onChronoStop: () -> Unit,
    onChronoSnapshot: () -> ChronoSynapseSnapshot
) {
    var snapshot by remember { mutableStateOf(initialSnapshot) }
    var selected by remember { mutableStateOf<Module?>(null) }
    var note by remember { mutableStateOf("") }
    var k3Word by remember { mutableStateOf("50k0k") }
    var k3Result by remember { mutableStateOf<String?>(null) }
    var k3Error by remember { mutableStateOf<String?>(null) }
    var reaperExpression by remember { mutableStateOf("(6 * 7) - 1") }
    var reaperResult by remember { mutableStateOf<String?>(null) }
    var reaperError by remember { mutableStateOf<String?>(null) }
    var ventuPreview by remember { mutableStateOf<VentuPreviewInfo?>(null) }
    var ventuError by remember { mutableStateOf<String?>(null) }
    var ventuRendering by remember { mutableStateOf(false) }
    var mementoSnapshot by remember(mementoStore) {
        mutableStateOf(runCatching { mementoStore?.snapshot() }.getOrNull())
    }
    var mementoTitle by remember { mutableStateOf("") }
    var mementoBody by remember { mutableStateOf("") }
    var mementoType by remember { mutableIntStateOf(MementoRiftRecord.TYPE_TASK) }
    var mementoPriority by remember { mutableFloatStateOf(3f) }
    var mementoDueMs by remember { mutableStateOf("") }
    var mementoQuery by remember { mutableStateOf("") }
    var mementoNotices by remember { mutableStateOf<List<MementoRiftNotice>>(emptyList()) }
    var mementoError by remember { mutableStateOf<String?>(null) }
    var mementoMessage by remember { mutableStateOf<String?>(null) }
    val systemDensity = LocalDensity.current
    val uriHandler = LocalUriHandler.current
    CompositionLocalProvider(
        LocalDensity provides systemDensity
    ) {
        MaterialTheme(colorScheme = darkColorScheme(primary = Signal, secondary = Amber, background = Graphite, surface = Panel, onPrimary = Graphite, onBackground = Color.White, onSurface = Color.White)) {
        Column(
            Modifier.fillMaxSize().background(Graphite)
                .windowInsetsPadding(WindowInsets.safeDrawing)
                .padding(horizontal = 20.dp, vertical = 24.dp)
        ) {
            Text("🦆  DUCK ANTHEM", color = Signal, fontSize = 13.sp, fontWeight = FontWeight.Black)
            Spacer(Modifier.height(18.dp))
            Text(selected?.title ?: "DUCK ANTHEM", color = Color.White, fontSize = 32.sp, fontWeight = FontWeight.Black)
            Text(
                "MOBILE COMPANION · ${snapshot.layoutLabel()} · ABI v1",
                color = Muted,
                fontSize = 10.sp
            )
            Text(
                "${catalogModules.size} CATALOGUE SURFACES · 9 PEER REPOSITORIES",
                color = Amber,
                fontSize = 9.sp
            )
            Spacer(Modifier.height(16.dp))
            Surface(color = Panel, shape = MaterialTheme.shapes.medium, modifier = Modifier.fillMaxWidth()) {
                Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(5.dp)) {
                    Text(
                        "GLOBAL STATE · GENERATION ${snapshot.generation}",
                        color = Amber,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold
                    )
                    Text(
                        "LAYOUT ${snapshot.gridColumns} COLUMNS · K3 DEPTH ${snapshot.maxExpandedK3Depth}",
                        color = Color.White,
                        fontSize = 11.sp
                    )
                    Text(
                        "${snapshot.renderComplexityPermille / 10}% VISUAL BUDGET · ${snapshot.targetFrameRateHz} FPS TARGET",
                        color = Signal,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.SemiBold
                    )
                    Text(snapshot.cpuSummary(), color = Muted, fontSize = 10.sp)
                    Text(snapshot.audioSummary(), color = Muted, fontSize = 10.sp)
                    Text(
                        "HOST SERVICES ARE NOT CONNECTED · UNKNOWN IS NOT ZERO",
                        color = Muted,
                        fontSize = 9.sp
                    )
                }
            }
            Spacer(Modifier.height(16.dp))
            if (selected == null) {
                LazyVerticalGrid(
                    columns = GridCells.Fixed(snapshot.gridColumns.coerceIn(2, 4)),
                    modifier = Modifier.weight(1f),
                    verticalArrangement = Arrangement.spacedBy(10.dp),
                    horizontalArrangement = Arrangement.spacedBy(10.dp)
                ) {
                    items(modules + catalogModules) { module ->
                        Card(
                            onClick = { selected = module },
                            colors = CardDefaults.cardColors(containerColor = Panel),
                            modifier = Modifier.fillMaxWidth().height(92.dp)
                        ) {
                            Column(Modifier.padding(13.dp), verticalArrangement = Arrangement.Center) {
                                Text("＋", color = Signal, fontSize = 18.sp)
                                Text(module.title, color = Color.White, fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
                                Text(module.status, color = Amber, fontSize = 8.sp)
                            }
                        }
                    }
                }
            } else if (selected!!.title == "INSTALL CENTER") {
                AnthemInstallerCenter(onBack = { selected = null })
            } else {
                Text("MOBILE STATUS · ${selected!!.status}", color = Amber, fontSize = 10.sp, fontWeight = FontWeight.Bold)
                Spacer(Modifier.height(6.dp))
                Text(selected!!.detail, color = Color(0xFFE1DFD9), fontSize = 14.sp, lineHeight = 20.sp)
                selected!!.url?.let { target ->
                    Button(
                        onClick = { uriHandler.openUri(target) },
                        modifier = Modifier.fillMaxWidth()
                    ) {
                        Text("OPEN CANONICAL PROJECT")
                    }
                }
                Spacer(Modifier.height(16.dp))
                if (selected!!.title == "OS SELECTOR") {
                    OperatingSystemSelector()
                }
                if (selected!!.title == "FIELD NOTES") {
                    OutlinedTextField(
                        value = note,
                        onValueChange = { note = it.take(4000) },
                        label = { Text("Temporary session note") },
                        supportingText = { Text("Not saved to disk · max 4,000 characters") },
                        modifier = Modifier.fillMaxWidth(),
                        minLines = 4
                    )
                }
                if (selected!!.title == "K3 WORKBENCH") {
                    Spacer(Modifier.height(14.dp))
                    OutlinedTextField(
                        value = k3Word,
                        onValueChange = {
                            k3Word = it.take(63)
                            k3Error = null
                        },
                        label = { Text("Canonical K3 integer") },
                        supportingText = { Text("Radix 1000 · groups separated by k · signed int64") },
                        singleLine = true,
                        modifier = Modifier.fillMaxWidth()
                    )
                    Spacer(Modifier.height(10.dp))
                    Button(
                        onClick = {
                            try {
                                val (evaluation, updated) = onK3Evaluate(k3Word)
                                snapshot = updated
                                k3Result = "EXACT VALUE: ${evaluation.exactValue} · K3 DEPTH: ${evaluation.depth}"
                                k3Error = null
                            } catch (failure: IllegalArgumentException) {
                                k3Result = null
                                k3Error = "NON-CANONICAL K3 WORD"
                            } catch (failure: ArithmeticException) {
                                k3Result = null
                                k3Error = "OUTSIDE SIGNED INT64 RANGE"
                            } catch (failure: Exception) {
                                k3Result = null
                                k3Error = "NATIVE K3 EVALUATION FAILED"
                            }
                        },
                        modifier = Modifier.fillMaxWidth()
                    ) {
                        Text("EVALUATE WITH NATIVE K3")
                    }
                    k3Result?.let {
                        Text(it, color = Amber, fontSize = 12.sp, fontWeight = FontWeight.Bold)
                        Text("GLOBAL STATE GENERATION ${snapshot.generation}", color = Muted, fontSize = 10.sp)
                    }
                    k3Error?.let { Text(it, color = Signal, fontSize = 11.sp) }
                }
                if (selected!!.title == "REAPER EVALUATOR") {
                    Spacer(Modifier.height(14.dp))
                    OutlinedTextField(
                        value = reaperExpression,
                        onValueChange = {
                            reaperExpression = it.take(4096)
                            reaperError = null
                        },
                        label = { Text("Pure signed-i64 expression") },
                        supportingText = { Text("C17 · lexer → parser → typed IR → verified execution · max 4096 UTF-8 bytes") },
                        modifier = Modifier.fillMaxWidth(),
                        minLines = 2
                    )
                    Spacer(Modifier.height(10.dp))
                    Button(
                        onClick = {
                            try {
                                val (value, updated) = onReaperEvaluate(reaperExpression)
                                snapshot = updated
                                reaperResult = "EXACT RESULT: " + value
                                reaperError = null
                            } catch (failure: ArithmeticException) {
                                reaperResult = null
                                reaperError = failure.message ?: "ARITHMETIC ERROR"
                            } catch (failure: IllegalArgumentException) {
                                reaperResult = null
                                reaperError = failure.message ?: "UNSUPPORTED OR INVALID EXPRESSION"
                            } catch (failure: Exception) {
                                reaperResult = null
                                reaperError = "NATIVE REAPER EVALUATION FAILED"
                            }
                        },
                        modifier = Modifier.fillMaxWidth()
                    ) {
                        Text("EVALUATE WITH REAPER C17")
                    }
                    reaperResult?.let {
                        Text(it, color = Amber, fontSize = 12.sp, fontWeight = FontWeight.Bold)
                        Text("RESULT RECORDED IN GLOBAL EVENT JOURNAL · GENERATION ${snapshot.generation}", color = Muted, fontSize = 10.sp)
                    }
                    reaperError?.let { Text(it, color = Signal, fontSize = 11.sp) }
                }
                if (selected!!.title == "MEMENTO") {
                    val store = mementoStore
                    if (store == null) {
                        Column(
                            modifier = Modifier.weight(1f).verticalScroll(rememberScrollState()),
                            verticalArrangement = Arrangement.spacedBy(10.dp)
                        ) {
                        Text("RIFT CAPSULE UNAVAILABLE", color = Signal, fontSize = 12.sp, fontWeight = FontWeight.Bold)
                        Text(mementoOpenError ?: "The native MEMENTO store could not be opened.", color = Muted, fontSize = 11.sp)
                        Text("Existing files are not reset or overwritten automatically. The rest of DAK ANTHEM remains available.", color = Muted, fontSize = 11.sp)
                        }
                    } else {
                        Column(
                            modifier = Modifier.weight(1f).verticalScroll(rememberScrollState()),
                            verticalArrangement = Arrangement.spacedBy(10.dp)
                        ) {
                            Text(
                                "LOCAL RIFT CAPSULE · REVISION ${mementoSnapshot?.revision ?: 0L} · ANDROID PRIVATE STORAGE",
                                color = Amber,
                                fontSize = 10.sp,
                                fontWeight = FontWeight.Bold
                            )
                            Text(
                                "Create typed tasks, memos and alerts. Records are validated by MEMENTO's C11 RIFT engine and saved in its versioned Capsule format. No cloud sync or background notification delivery is active.",
                                color = Muted,
                                fontSize = 11.sp,
                                lineHeight = 16.sp
                            )
                            OutlinedTextField(
                                value = mementoTitle,
                                onValueChange = { mementoTitle = it.take(240); mementoError = null },
                                label = { Text("Title") },
                                singleLine = true,
                                modifier = Modifier.fillMaxWidth()
                            )
                            OutlinedTextField(
                                value = mementoBody,
                                onValueChange = { mementoBody = it.take(2048); mementoError = null },
                                label = { Text("Details") },
                                minLines = 3,
                                modifier = Modifier.fillMaxWidth()
                            )
                            Text("RECORD TYPE", color = Amber, fontSize = 10.sp, fontWeight = FontWeight.Bold)
                            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                                FilterChip(
                                    selected = mementoType == MementoRiftRecord.TYPE_TASK,
                                    onClick = { mementoType = MementoRiftRecord.TYPE_TASK },
                                    label = { Text("TASK") }
                                )
                                FilterChip(
                                    selected = mementoType == MementoRiftRecord.TYPE_MEMO,
                                    onClick = { mementoType = MementoRiftRecord.TYPE_MEMO },
                                    label = { Text("MEMO") }
                                )
                                FilterChip(
                                    selected = mementoType == MementoRiftRecord.TYPE_ALERT,
                                    onClick = { mementoType = MementoRiftRecord.TYPE_ALERT },
                                    label = { Text("ALERT") }
                                )
                            }
                            Text("PRIORITY · ${mementoPriority.toInt()} / 10", color = Muted, fontSize = 10.sp)
                            Slider(
                                value = mementoPriority,
                                onValueChange = { mementoPriority = it },
                                valueRange = 0f..10f,
                                steps = 9
                            )
                            OutlinedTextField(
                                value = mementoDueMs,
                                onValueChange = { mementoDueMs = it.filter(Char::isDigit).take(16) },
                                label = { Text("Due time · Unix milliseconds · optional") },
                                supportingText = { Text("Leave empty when the record has no due time.") },
                                singleLine = true,
                                modifier = Modifier.fillMaxWidth()
                            )
                            Button(
                                onClick = {
                                    try {
                                        val due = if (mementoDueMs.isBlank()) 0L
                                            else mementoDueMs.toLongOrNull()
                                                ?: throw IllegalArgumentException("DUE_TIME_INVALID")
                                        store.add(
                                            title = mementoTitle,
                                            body = mementoBody,
                                            type = mementoType,
                                            priority = mementoPriority.toInt(),
                                            dueEpochMs = due,
                                            createdMs = System.currentTimeMillis()
                                        )
                                        mementoTitle = ""
                                        mementoBody = ""
                                        mementoDueMs = ""
                                        mementoSnapshot = store.snapshot(mementoQuery)
                                        mementoError = null
                                        mementoMessage = "RECORD VALIDATED AND SAVED TO CAPSULE"
                                    } catch (failure: Exception) {
                                        mementoError = failure.message ?: "MEMENTO_SAVE_FAILED"
                                        mementoMessage = null
                                    }
                                },
                                modifier = Modifier.fillMaxWidth(),
                                enabled = mementoTitle.isNotBlank()
                            ) {
                                Text("SAVE RIFT RECORD")
                            }
                            OutlinedTextField(
                                value = mementoQuery,
                                onValueChange = { mementoQuery = it.take(512) },
                                label = { Text("Search title and details") },
                                singleLine = true,
                                modifier = Modifier.fillMaxWidth()
                            )
                            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                OutlinedButton(
                                    onClick = {
                                        try {
                                            mementoSnapshot = store.snapshot(mementoQuery)
                                            mementoError = null
                                            mementoMessage = "${mementoSnapshot?.records?.size ?: 0} MATCHING RECORDS"
                                        } catch (failure: Exception) {
                                            mementoError = failure.message ?: "MEMENTO_SEARCH_FAILED"
                                        }
                                    },
                                    modifier = Modifier.weight(1f)
                                ) { Text("SEARCH") }
                                OutlinedButton(
                                    onClick = {
                                        try {
                                            mementoQuery = ""
                                            mementoSnapshot = store.snapshot()
                                            mementoNotices = emptyList()
                                            mementoError = null
                                        } catch (failure: Exception) {
                                            mementoError = failure.message ?: "MEMENTO_REFRESH_FAILED"
                                        }
                                    },
                                    modifier = Modifier.weight(1f)
                                ) { Text("SHOW ALL") }
                            }
                            Button(
                                onClick = {
                                    try {
                                        val now = System.currentTimeMillis()
                                        mementoNotices = store.projectNotifications(
                                            now,
                                            7L * 24L * 60L * 60L * 1000L
                                        )
                                        mementoMessage = "DETERMINISTIC SEVEN-DAY PROJECTION · NO OS NOTIFICATIONS SENT"
                                        mementoError = null
                                    } catch (failure: Exception) {
                                        mementoError = failure.message ?: "MEMENTO_PROJECTION_FAILED"
                                    }
                                },
                                modifier = Modifier.fillMaxWidth()
                            ) { Text("PROJECT DUE RECORDS · 7 DAYS") }
                            mementoMessage?.let {
                                Text(it, color = Amber, fontSize = 10.sp, fontWeight = FontWeight.Bold)
                            }
                            mementoError?.let { Text(it, color = Signal, fontSize = 11.sp) }
                            if (mementoNotices.isNotEmpty()) {
                                Text("DUE / OVERDUE", color = Amber, fontSize = 11.sp, fontWeight = FontWeight.Bold)
                                mementoNotices.forEach { notice ->
                                    Text(
                                        (if (notice.overdue) "OVERDUE · " else "UPCOMING · ") +
                                            notice.title + " · " + DateFormat.getDateTimeInstance().format(Date(notice.dueEpochMs)),
                                        color = if (notice.overdue) Signal else Color.White,
                                        fontSize = 11.sp
                                    )
                                }
                            }
                            Text(
                                "RECORDS · ${mementoSnapshot?.records?.size ?: 0} / 128",
                                color = Amber,
                                fontSize = 11.sp,
                                fontWeight = FontWeight.Bold
                            )
                            (mementoSnapshot?.records ?: emptyList()).forEach { record ->
                                Card(
                                    colors = CardDefaults.cardColors(containerColor = Panel),
                                    modifier = Modifier.fillMaxWidth()
                                ) {
                                    Column(
                                        Modifier.padding(12.dp),
                                        verticalArrangement = Arrangement.spacedBy(6.dp)
                                    ) {
                                        Text(record.title, color = Color.White, fontSize = 14.sp, fontWeight = FontWeight.Bold)
                                        Text(
                                            "${record.typeLabel()} · ${record.statusLabel()} · PRIORITY ${record.priority}",
                                            color = Amber,
                                            fontSize = 9.sp
                                        )
                                        if (record.body.isNotBlank()) {
                                            Text(record.body, color = Muted, fontSize = 11.sp)
                                        }
                                        if (record.dueEpochMs > 0L) {
                                            Text(
                                                "DUE · " + DateFormat.getDateTimeInstance().format(Date(record.dueEpochMs)),
                                                color = Muted,
                                                fontSize = 10.sp
                                            )
                                        }
                                        if (record.status != MementoRiftRecord.STATUS_CRYSTALLIZED) {
                                            TextButton(
                                                onClick = {
                                                    try {
                                                        val target = if (record.status == MementoRiftRecord.STATUS_ACTIVE) {
                                                            MementoRiftRecord.STATUS_ARCHIVED
                                                        } else {
                                                            MementoRiftRecord.STATUS_ACTIVE
                                                        }
                                                        store.transition(
                                                            record.id,
                                                            target,
                                                            maxOf(System.currentTimeMillis(), record.updatedMs)
                                                        )
                                                        mementoSnapshot = store.snapshot(mementoQuery)
                                                        mementoError = null
                                                        mementoMessage = "LIFECYCLE TRANSITION COMMITTED"
                                                    } catch (failure: Exception) {
                                                        mementoError = failure.message ?: "MEMENTO_TRANSITION_FAILED"
                                                    }
                                                }
                                            ) {
                                                Text(
                                                    if (record.status == MementoRiftRecord.STATUS_ACTIVE) "ARCHIVE"
                                                    else "RESTORE"
                                                )
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if (selected!!.title == "VENTU PREVIEW") {
                    Spacer(Modifier.height(14.dp))
                    Text(
                        "EAST COAST · 93 BPM · 1 BAR · 22.05 KHZ",
                        color = Amber,
                        fontSize = 10.sp,
                        fontWeight = FontWeight.Bold
                    )
                    Button(
                        enabled = !ventuRendering,
                        onClick = {
                            if (!ventuRendering) {
                                ventuRendering = true
                                ventuError = null
                                onVentuRender { result ->
                                    ventuRendering = false
                                    result.onSuccess { (preview, updated) ->
                                        ventuPreview = preview
                                        snapshot = updated
                                    }.onFailure { failure ->
                                        ventuPreview = null
                                        ventuError = failure.message ?: "NATIVE VENTUSAMPLE RENDER FAILED"
                                    }
                                }
                            }
                        },
                        modifier = Modifier.fillMaxWidth()
                    ) {
                        Text(if (ventuRendering) "RENDERING OFFLINE PCM…" else "GENERATE NATIVE PCM PREVIEW")
                    }
                    ventuPreview?.let { preview ->
                        Spacer(Modifier.height(12.dp))
                        Text(
                            "${preview.durationSeconds} SEC · ${preview.frameCount} FRAMES",
                            color = Color.White,
                            fontSize = 11.sp
                        )
                        Text(
                            "PEAK ${preview.peak} · RMS ${preview.rms}",
                            color = Muted,
                            fontSize = 10.sp
                        )
                        Canvas(
                            modifier = Modifier.fillMaxWidth()
                                .height(112.dp)
                                .background(Panel, MaterialTheme.shapes.small)
                        ) {
                            val points = preview.waveform
                            if (points.size > 1) {
                                val mid = size.height / 2f
                                val scale = size.height * 0.44f
                                val dx = size.width / (points.size - 1).toFloat()
                                for (index in 0 until points.lastIndex) {
                                    drawLine(
                                        color = Signal,
                                        start = Offset(index * dx, mid - points[index] * scale),
                                        end = Offset((index + 1) * dx, mid - points[index + 1] * scale),
                                        strokeWidth = 1.25f
                                    )
                                }
                            }
                        }
                        Text(
                            "PCM REMAINS IN NATIVE VENTUSAMPLE STORAGE · PREVIEW IS OFFLINE",
                            color = Muted,
                            fontSize = 9.sp
                        )
                        Text(
                            "GLOBAL AUDIO TOKEN ${preview.token} · STATE GENERATION ${snapshot.generation}",
                            color = Muted,
                            fontSize = 9.sp
                        )
                    }
                    ventuError?.let { Text(it, color = Signal, fontSize = 11.sp) }
                }
                if (selected!!.title != "MEMENTO") Spacer(Modifier.weight(1f))
                Button(onClick = { selected = null }, modifier = Modifier.fillMaxWidth()) {
                    Text("RETURN TO MODULES")
                }
            }
            Spacer(Modifier.height(12.dp))
            Text("DAK ANTHEM / NATIVE CONTINUUM PREVIEW", color = Muted, fontSize = 9.sp)
        }
        }
    }
}
