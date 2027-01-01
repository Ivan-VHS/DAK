package org.ivanvhs.dakshell

import android.content.Intent
import android.content.pm.PackageManager
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

data class LaunchableApp(val label: String, val packageName: String)

internal fun filterLauncherApps(apps: List<LaunchableApp>, query: String): List<LaunchableApp> =
    apps.filter { it.label.contains(query, ignoreCase = true) }

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val apps = queryLaunchableApps()
        setContent { DakShellHome(apps) }
    }

    @Suppress("DEPRECATION")
    private fun queryLaunchableApps(): List<LauncherEntry> {
        val intent = Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER)
        return packageManager.queryIntentActivities(intent, PackageManager.MATCH_DEFAULT_ONLY)
            .mapNotNull { resolved ->
                val info = resolved.activityInfo ?: return@mapNotNull null
                if (info.packageName == packageName) return@mapNotNull null
                val label = info.loadLabel(packageManager)?.toString()?.trim().orEmpty()
                if (label.isBlank()) null else LauncherEntry(label, info.packageName)
            }
            .distinctBy { it.packageName }
            .sortedBy { it.label.lowercase() }
    }
}

@Composable
private fun DakShellHome(apps: List<LauncherEntry>) {
    var query by remember { mutableStateOf("") }
    var themeIndex by remember { mutableStateOf(0) }
    var launchError by remember { mutableStateOf<String?>(null) }
    val themes = listOf("Sovereign Dark", "Plasma Night", "Crimson Alert")
    val accents = listOf(Color(0xFFD4AF37), Color(0xFF00E5FF), Color(0xFFFF3D3D))
    val accent = accents[themeIndex]
    val filtered = filterLauncherEntries(apps, query)
    val context = LocalContext.current

    MaterialTheme {
        Surface(modifier = Modifier.fillMaxSize(), color = Color(0xFF050508)) {
            Column(modifier = Modifier.fillMaxSize().padding(horizontal = 20.dp, vertical = 22.dp)) {
                Row(modifier = Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.SpaceBetween) {
                    Column {
                        Text("DAK", color = accent, fontSize = 13.sp, fontWeight = FontWeight.Bold, letterSpacing = 3.sp)
                        Text("SHELL", color = Color(0xFFF0F0F5), fontSize = 29.sp, fontWeight = FontWeight.Black, letterSpacing = 1.sp)
                    }
                    Text(
                        text = themes[themeIndex].uppercase(),
                        color = accent,
                        fontSize = 10.sp,
                        fontWeight = FontWeight.Bold,
                        modifier = Modifier.border(1.dp, accent.copy(alpha = 0.65f), RoundedCornerShape(4.dp))
                            .clickable { themeIndex = (themeIndex + 1) % themes.size }
                            .padding(horizontal = 12.dp, vertical = 10.dp)
                    )
                }
                Spacer(Modifier.height(20.dp))
                Box(modifier = Modifier.fillMaxWidth().background(Color(0xFF121216), RoundedCornerShape(8.dp)).border(1.dp, Color(0xFF303039), RoundedCornerShape(8.dp)).padding(horizontal = 14.dp, vertical = 13.dp)) {
                    if (query.isEmpty()) Text("Search applications", color = Color(0xFFA0A0B0), fontSize = 14.sp)
                    BasicTextField(value = query, onValueChange = { query = it }, singleLine = true, textStyle = androidx.compose.ui.text.TextStyle(color = Color(0xFFF0F0F5), fontSize = 14.sp), modifier = Modifier.fillMaxWidth())
                }
                Spacer(Modifier.height(18.dp))
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text("APPLICATIONS", color = Color(0xFFA0A0B0), fontSize = 10.sp, fontWeight = FontWeight.Bold, letterSpacing = 2.sp)
                    Spacer(Modifier.weight(1f))
                    Text(filtered.size.toString().padStart(2, '0'), color = accent, fontSize = 11.sp)
                }
                Spacer(Modifier.height(12.dp))
                if (filtered.isEmpty()) {
                    Text("No launchable applications found.", color = Color(0xFFA0A0B0), fontSize = 13.sp, modifier = Modifier.padding(vertical = 18.dp))
                } else {
                    LazyVerticalGrid(columns = GridCells.Adaptive(minSize = 94.dp), modifier = Modifier.weight(1f), contentPadding = PaddingValues(bottom = 18.dp), horizontalArrangement = Arrangement.spacedBy(10.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                        items(filtered, key = { it.packageName }) { app ->
                            Column(
                                modifier = Modifier.fillMaxWidth().background(Color(0xFF121216), RoundedCornerShape(8.dp)).border(1.dp, Color(0xFF282832), RoundedCornerShape(8.dp)).clickable {
                                    val launch = context.packageManager.getLaunchIntentForPackage(app.packageName)
                                    if (launch == null) launchError = "Android did not expose a launch activity for " + app.label
                                    else { launchError = null; context.startActivity(launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
                                }.padding(horizontal = 8.dp, vertical = 14.dp),
                                horizontalAlignment = Alignment.CenterHorizontally,
                                verticalArrangement = Arrangement.Center
                            ) {
                                Box(modifier = Modifier.size(42.dp).background(accent.copy(alpha = 0.14f), RoundedCornerShape(12.dp)).border(1.dp, accent.copy(alpha = 0.7f), RoundedCornerShape(12.dp)), contentAlignment = Alignment.Center) {
                                    Text(app.label.firstOrNull()?.uppercase() ?: "•", color = accent, fontSize = 18.sp, fontWeight = FontWeight.Bold)
                                }
                                Spacer(Modifier.height(9.dp))
                                Text(app.label, color = Color(0xFFF0F0F5), fontSize = 11.sp, fontWeight = FontWeight.Medium, maxLines = 2)
                            }
                        }
                    }
                }
                launchError?.let { Text(it, color = Color(0xFFFF3D3D), fontSize = 12.sp, modifier = Modifier.padding(top = 8.dp)) }
                Text("Native Android Home companion • no privileged services", color = Color(0xFFA0A0B0), fontSize = 10.sp, modifier = Modifier.padding(top = 10.dp))
            }
        }
    }
}