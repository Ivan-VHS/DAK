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
import androidx.compose.ui.res.colorResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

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
    val accent = when (themeIndex) {
        0 -> colorResource(R.color.dak_sovereign_dark_sovereign_gold)
        1 -> colorResource(R.color.dak_plasma_night_plasma_cyan)
        else -> colorResource(R.color.dak_crimson_alert_critical_crimson)
    }
    val background = colorResource(R.color.dak_sovereign_dark_void_black)
    val panel = colorResource(R.color.dak_sovereign_dark_carbon_surface)
    val primary = colorResource(R.color.dak_sovereign_dark_primary_text)
    val secondary = colorResource(R.color.dak_sovereign_dark_secondary_text)
    val critical = colorResource(R.color.dak_crimson_alert_critical_crimson)
    val scale = if (themeIndex == 2) 1.15f else 1f
    val filtered = filterLauncherEntries(apps, query)
    val context = LocalContext.current

    MaterialTheme {
        Surface(modifier = Modifier.fillMaxSize(), color = background) {
            Column(modifier = Modifier.fillMaxSize().padding(horizontal = 20.dp * scale, vertical = 22.dp * scale)) {
                Row(modifier = Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.SpaceBetween) {
                    Column {
                        Text("DAK", color = accent, fontSize = 13.sp, fontWeight = FontWeight.Bold, letterSpacing = 3.sp)
                        Text("SHELL", color = primary, fontSize = (29f * scale).sp, fontWeight = FontWeight.Black, letterSpacing = 1.sp)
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
                Spacer(Modifier.height(20.dp * scale))
                Box(modifier = Modifier.fillMaxWidth().background(panel, RoundedCornerShape(8.dp)).border(1.dp, Color(0xFF303039), RoundedCornerShape(8.dp)).padding(horizontal = 14.dp, vertical = 13.dp)) {
                    BasicTextField(
                        value = query,
                        onValueChange = { query = it },
                        singleLine = true,
                        textStyle = androidx.compose.ui.text.TextStyle(color = primary, fontSize = (14f * scale).sp),
                        modifier = Modifier.fillMaxWidth(),
                        decorationBox = { innerTextField ->
                            Box {
                                if (query.isEmpty()) Text("Search applications", color = secondary, fontSize = (14f * scale).sp)
                                innerTextField()
                            }
                        }
                    )
                }
                Spacer(Modifier.height(18.dp * scale))
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text("APPLICATIONS", color = secondary, fontSize = (10f * scale).sp, fontWeight = FontWeight.Bold, letterSpacing = 2.sp)
                    Spacer(Modifier.weight(1f))
                    Text(filtered.size.toString().padStart(2, '0'), color = accent, fontSize = 11.sp)
                }
                Spacer(Modifier.height(12.dp * scale))
                if (filtered.isEmpty()) {
                    Text("No launchable applications found.", color = secondary, fontSize = (13f * scale).sp, modifier = Modifier.padding(vertical = 18.dp))
                } else {
                    LazyVerticalGrid(columns = GridCells.Adaptive(minSize = 94.dp), modifier = Modifier.weight(1f), contentPadding = PaddingValues(bottom = 18.dp), horizontalArrangement = Arrangement.spacedBy(10.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                        items(filtered, key = { it.packageName }) { app ->
                            Column(
                                modifier = Modifier.fillMaxWidth().background(panel, RoundedCornerShape(8.dp)).border(1.dp, Color(0xFF282832), RoundedCornerShape(8.dp)).clickable {
                                    val launch = context.packageManager.getLaunchIntentForPackage(app.packageName)
                                    if (launch == null) launchError = "Android did not expose a launch activity for " + app.label
                                    else { launchError = null; context.startActivity(launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
                                }.padding(horizontal = 8.dp, vertical = 14.dp),
                                horizontalAlignment = Alignment.CenterHorizontally,
                                verticalArrangement = Arrangement.Center
                            ) {
                                Box(modifier = Modifier.size(42.dp * scale).background(accent.copy(alpha = 0.14f), RoundedCornerShape(12.dp)).border(1.dp, accent.copy(alpha = 0.7f), RoundedCornerShape(12.dp)), contentAlignment = Alignment.Center) {
                                    Text(app.label.firstOrNull()?.uppercase() ?: "•", color = accent, fontSize = (18f * scale).sp, fontWeight = FontWeight.Bold)
                                }
                                Spacer(Modifier.height(9.dp * scale))
                                Text(app.label, color = primary, fontSize = (11f * scale).sp, fontWeight = FontWeight.Medium, maxLines = 2)
                            }
                        }
                    }
                }
                launchError?.let { Text(it, color = critical, fontSize = (12f * scale).sp, modifier = Modifier.padding(top = 8.dp)) }
                Text("Native Android Home companion • no privileged services", color = secondary, fontSize = (10f * scale).sp, modifier = Modifier.padding(top = 10.dp))
            }
        }
    }
}