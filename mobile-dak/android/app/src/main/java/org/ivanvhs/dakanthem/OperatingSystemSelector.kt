package org.ivanvhs.dakanthem

import android.content.Context
import android.os.Build
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.RadioButton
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
import org.json.JSONObject

private data class OsChoice(
    val id: String,
    val name: String,
    val status: String,
    val availability: String,
    val description: String
)

private data class OsChoiceCatalog(
    val bootHandoffAvailable: Boolean,
    val bootHandoffReason: String,
    val entries: List<OsChoice>
)

private val OsPanel = Color(0xFF191A1B)
private val OsPanelRaised = Color(0xFF242527)
private val OsText = Color(0xFFF0ECE4)
private val OsMuted = Color(0xFF999791)
private val OsSignal = Color(0xFFE12C28)
private val OsAmber = Color(0xFFD2A34C)
private val OsOlive = Color(0xFFA0A672)

@Composable
internal fun OperatingSystemSelector() {
    val context = LocalContext.current
    val preferences = remember {
        context.getSharedPreferences("dak-anthem-os-choice", Context.MODE_PRIVATE)
    }
    val catalog = remember { loadOsChoiceCatalog(context) }
    var selectedId by remember {
        mutableStateOf(preferences.getString("preferred_os", "android") ?: "android")
    }

    Column(
        modifier = Modifier.fillMaxWidth(),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        Text(
            "OS TARGET PREFERENCE",
            color = OsAmber,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold
        )
        Text(
            "${Build.MANUFACTURER} ${Build.MODEL} · ${Build.DEVICE}",
            color = OsMuted,
            fontSize = 10.sp
        )
        Text(
            "Choose the system you want to mark as your preferred target. This setting is stored locally on this phone.",
            color = OsText,
            fontSize = 13.sp,
            lineHeight = 18.sp
        )

        if (catalog.entries.isEmpty()) {
            Text(
                "OS CHOICES UNAVAILABLE · ${catalog.bootHandoffReason}",
                color = OsSignal,
                fontSize = 11.sp
            )
        } else {
            catalog.entries.forEach { entry ->
                val selected = selectedId == entry.id
                Card(
                    onClick = {
                        selectedId = entry.id
                        preferences.edit().putString("preferred_os", entry.id).apply()
                    },
                    modifier = Modifier.fillMaxWidth(),
                    colors = CardDefaults.cardColors(
                        containerColor = if (selected) OsPanelRaised else OsPanel
                    ),
                    border = BorderStroke(
                        width = if (selected) 1.5.dp else 1.dp,
                        color = if (selected) OsSignal else Color(0xFF414245)
                    )
                ) {
                    Row(
                        modifier = Modifier.fillMaxWidth().padding(12.dp),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Column(modifier = Modifier.weight(1f)) {
                            Text(
                                entry.name,
                                color = OsText,
                                fontSize = 15.sp,
                                fontWeight = FontWeight.Black
                            )
                            Text(
                                entry.status,
                                color = if (entry.availability == "running") OsOlive else OsAmber,
                                fontSize = 9.sp,
                                fontWeight = FontWeight.Bold
                            )
                            Spacer(Modifier.height(5.dp))
                            Text(
                                entry.description,
                                color = OsMuted,
                                fontSize = 11.sp,
                                lineHeight = 16.sp
                            )
                        }
                        RadioButton(
                            selected = selected,
                            onClick = {
                                selectedId = entry.id
                                preferences.edit().putString("preferred_os", entry.id).apply()
                            }
                        )
                    }
                }
            }
        }

        Text(
            "SAVED LOCAL PREFERENCE · ${catalog.entries.firstOrNull { it.id == selectedId }?.name ?: "ANDROID"}",
            color = OsOlive,
            fontSize = 10.sp,
            fontWeight = FontWeight.Bold
        )
        Card(
            modifier = Modifier.fillMaxWidth(),
            colors = CardDefaults.cardColors(containerColor = OsPanel)
        ) {
            Column(Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text(
                    if (catalog.bootHandoffAvailable) "BOOT CONTROL CONNECTED" else "BOOT HANDOFF NOT CONNECTED",
                    color = OsSignal,
                    fontSize = 10.sp,
                    fontWeight = FontWeight.Bold
                )
                Text(
                    catalog.bootHandoffReason.ifBlank {
                        "A privileged, model-specific boot-control provider is required before a real OS switch can occur."
                    },
                    color = OsMuted,
                    fontSize = 11.sp,
                    lineHeight = 16.sp
                )
                Text(
                    "This selector does not reboot the phone, change boot slots, unlock the bootloader or flash firmware.",
                    color = OsText,
                    fontSize = 11.sp,
                    lineHeight = 16.sp
                )
            }
        }
    }
}

private fun loadOsChoiceCatalog(context: Context): OsChoiceCatalog {
    return runCatching {
        val raw = context.assets.open("os-choices.v1.json")
            .bufferedReader()
            .use { it.readText() }
        val root = JSONObject(raw)
        check(root.optString("contract") == "dak-anthem.os-choices.v1" && root.optInt("version") == 1) {
            "Unsupported DAK ANTHEM OS choice contract"
        }
        val handoff = root.optJSONObject("boot_handoff") ?: JSONObject()
        val entries = root.optJSONArray("entries")
        val choices = buildList {
            if (entries != null) {
                for (index in 0 until entries.length()) {
                    val item = entries.optJSONObject(index) ?: continue
                    val id = item.optString("id")
                    val name = item.optString("name")
                    if (id.isBlank() || name.isBlank()) continue
                    add(
                        OsChoice(
                            id = id,
                            name = name,
                            status = item.optString("status", "NOT AVAILABLE"),
                            availability = item.optString("availability", "unknown"),
                            description = item.optString("description")
                        )
                    )
                }
            }
        }
        OsChoiceCatalog(
            bootHandoffAvailable = handoff.optBoolean("available", false),
            bootHandoffReason = handoff.optString(
                "reason",
                "No qualified boot-control provider is registered."
            ),
            entries = choices
        )
    }.getOrElse { failure ->
        OsChoiceCatalog(
            bootHandoffAvailable = false,
            bootHandoffReason = "Could not load OS choices: ${failure.message ?: "unknown catalogue error"}",
            entries = emptyList()
        )
    }
}
