package org.ivanvhs.dakanthem

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

private data class InstallerChoice(
    val id: String,
    val title: String,
    val state: String,
    val description: String
)

@Composable
internal fun AnthemInstallerCenter(onBack: () -> Unit) {
    var selectedId by rememberSaveable { mutableStateOf("android") }
    var notice by remember { mutableStateOf("Choose an option to review. This does not change the device boot menu.") }
    val yellow = Color(0xFFF1CC29)
    val choices = listOf(
        InstallerChoice(
            "dak",
            "DAK ANTHEM",
            "DEVICE PORT REQUIRED",
            "DAK's mobile operating system. A signed image and a qualified device-specific boot path are required."
        ),
        InstallerChoice(
            "android",
            "ANDROID",
            "CURRENT SYSTEM",
            "Keep the Android system already installed on this phone. No firmware or boot settings are changed."
        ),
        InstallerChoice(
            "recovery",
            "RECOVERY",
            "RESTORE PATH REQUIRED",
            "Review the rescue or return-to-stock environment for this exact device model and firmware baseline."
        )
    )
    val chosen = choices.first { it.id == selectedId }

    Column(
        modifier = Modifier
            .fillMaxWidth()
            .heightIn(max = 560.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        Text(
            "DAK ANTHEM / INSTALL CENTER",
            color = yellow,
            fontSize = 10.sp,
            fontWeight = FontWeight.Bold
        )
        Text(
            "Choose your system",
            color = Color.White,
            fontSize = 24.sp,
            fontWeight = FontWeight.Black
        )
        Text(
            "A compact OS selector integrated into the native Android companion.",
            color = Color(0xFF9A9DA5),
            fontSize = 12.sp,
            lineHeight = 18.sp
        )

        choices.forEach { choice ->
            val active = choice.id == selectedId
            Card(
                onClick = {
                    selectedId = choice.id
                    notice = "\${choice.title} selected for review only. The device boot manager is not connected."
                },
                modifier = Modifier.fillMaxWidth(),
                shape = RoundedCornerShape(5.dp),
                border = BorderStroke(1.dp, if (active) yellow else Color(0xFF34363B)),
                colors = CardDefaults.cardColors(
                    containerColor = if (active) Color(0xFF292511) else Color(0xFF1B1B20)
                )
            ) {
                Column(
                    modifier = Modifier.padding(14.dp),
                    verticalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text(
                            choice.title,
                            color = if (active) yellow else Color.White,
                            fontSize = 14.sp,
                            fontWeight = FontWeight.Bold
                        )
                        Text(
                            if (active) "SELECTED" else choice.state,
                            color = if (active) yellow else Color(0xFF999999),
                            fontSize = 8.sp,
                            fontWeight = FontWeight.Bold
                        )
                    }
                    Text(
                        choice.description,
                        color = Color(0xFFB7B7B7),
                        fontSize = 11.sp,
                        lineHeight = 16.sp
                    )
                }
            }
        }

        Card(
            modifier = Modifier.fillMaxWidth(),
            shape = RoundedCornerShape(5.dp),
            colors = CardDefaults.cardColors(containerColor = Color(0xFF211F16))
        ) {
            Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("INSTALLATION STATUS", color = yellow, fontSize = 9.sp, fontWeight = FontWeight.Bold)
                Text("NATIVE BOOT MANAGER OFFLINE", color = Color.White, fontSize = 12.sp, fontWeight = FontWeight.Bold)
                Text(
                    "No device port, verified boot image or hardware writer is connected. Unlock, flash, partition and boot-slot operations are intentionally unavailable.",
                    color = Color(0xFFC0BBA8),
                    fontSize = 10.sp,
                    lineHeight = 15.sp
                )
            }
        }

        Text(notice, color = Color(0xFFB9B9B9), fontSize = 10.sp, lineHeight = 15.sp)
        Button(
            onClick = {
                notice = "\${chosen.title} is the current preview selection. No installation or reboot action was performed."
            },
            modifier = Modifier.fillMaxWidth(),
            colors = ButtonDefaults.buttonColors(
                containerColor = yellow,
                contentColor = Color(0xFF111111)
            )
        ) {
            Text("REVIEW \${chosen.title}", fontWeight = FontWeight.Bold, fontSize = 11.sp)
        }
        OutlinedButton(onClick = onBack, modifier = Modifier.fillMaxWidth()) {
            Text("RETURN TO MODULES")
        }
        Spacer(Modifier.height(4.dp))
    }
}
