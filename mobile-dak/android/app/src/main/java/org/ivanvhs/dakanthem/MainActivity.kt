package org.ivanvhs.dakanthem

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

private val Graphite = Color(0xFF101114)
private val Panel = Color(0xFF1B1B20)
private val Signal = Color(0xFFD75B50)
private val Amber = Color(0xFFD3A45E)

private data class Module(val title: String, val status: String, val detail: String)
private val modules = listOf(
    Module("COMMAND", "HOST DISCONNECTED", "Command routing is unavailable until the trusted DAK host is installed and grants a scoped capability. No shell is exposed by this preview."),
    Module("ARCHIVE", "LOCAL SHELL", "Archive navigation is prepared. File access will use Android's user-selected document picker and scoped URI permissions."),
    Module("SIGNAL", "NO SERVICE", "Radio, network and messaging telemetry are not exposed by this preview. No sensor or radio state is fabricated."),
    Module("EVIDENCE", "READ-ONLY CONTRACT", "Evidence inspection will accept user-selected sources and preserve origin, timestamp, hash and uncertainty. Driver installation is not supported."),
    Module("TERMINAL", "EXECUTION DISABLED", "There is no arbitrary command execution, root shell or privileged terminal in the mobile companion."),
    Module("FIELD NOTES", "SESSION-LOCAL", "Notes remain in this screen's memory and are cleared when the process is recreated. Export and encrypted persistence require a later consent flow."),
    Module("ARSENAL", "CATALOG ONLY", "This module will list verified, signed and compatible packages. No installation or update action is enabled in this scaffold."),
    Module("SETTINGS", "CAPABILITY CONTROL", "Native host: not connected. No network, location, microphone or device-admin permissions are requested by this shell.")
)

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent { AnthemHome() }
    }
}

@Composable
private fun AnthemHome() {
    var selected by remember { mutableStateOf<Module?>(null) }
    var note by remember { mutableStateOf("") }
    MaterialTheme(colorScheme = darkColorScheme(primary = Signal, background = Graphite, surface = Panel)) {
        Column(
            Modifier.fillMaxSize().background(Graphite).windowInsetsPadding(WindowInsets.safeDrawing).padding(horizontal = 20.dp, vertical = 24.dp)
        ) {
            Text("IVAN-VHS / DAK ANTHEM", color = Signal, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            Spacer(Modifier.height(22.dp))
            Text(selected?.title ?: "MOBILE SHELL", color = Color.White, fontSize = 32.sp, fontWeight = FontWeight.Black)
            Text("ANDROID COMPANION · PREVIEW", color = Color.LightGray, fontSize = 10.sp)
            Spacer(Modifier.height(18.dp))
            Surface(color = Panel, shape = MaterialTheme.shapes.medium, modifier = Modifier.fillMaxWidth()) {
                Column(Modifier.padding(14.dp)) {
                    Text("NATIVE HOST / NOT CONNECTED", color = Amber, fontSize = 11.sp, fontWeight = FontWeight.Bold)
                    Text("Service capabilities remain denied until a trusted host supplies an authenticated grant.", color = Color.LightGray, fontSize = 12.sp)
                }
            }
            Spacer(Modifier.height(16.dp))
            if (selected == null) {
                LazyVerticalGrid(
                    columns = GridCells.Fixed(2),
                    modifier = Modifier.weight(1f),
                    verticalArrangement = Arrangement.spacedBy(10.dp),
                    horizontalArrangement = Arrangement.spacedBy(10.dp)
                ) {
                    items(modules) { module ->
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
            } else {
                Text(selected!!.detail, color = Color(0xFFE1DFD9), fontSize = 14.sp, lineHeight = 20.sp)
                Spacer(Modifier.height(16.dp))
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
                Spacer(Modifier.weight(1f))
                Button(onClick = { selected = null }, modifier = Modifier.fillMaxWidth()) {
                    Text("RETURN TO MODULES")
                }
            }
            Spacer(Modifier.height(12.dp))
            Text("DAK ANTHEM / CAPABILITY-SAFE PREVIEW", color = Color.Gray, fontSize = 9.sp)
        }
    }
}
