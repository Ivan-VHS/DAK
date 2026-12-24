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
    val mark: String,
    val state: String,
    val description: String
)

@Composable
internal fun AnthemInstallerCenter(onBack: () -> Unit) {
    var selectedId by rememberSaveable { mutableStateOf("android") }
    var notice by remember {
        mutableStateOf("Choose an option to review. This does not change the device boot menu.")
    }

    val yellow = Color(0xFFFFDB00)
    val ink = Color(0xFF111111)
    val muted = Color(0xFF686861)
    val surface = Color(0xFFF9F8F4)
    val raised = Color(0xFFF0EFEA)
    val border = Color(0xFFD4D3CC)

    val choices = listOf(
        InstallerChoice(
            id = "dak",
            title = "DAK",
            mark = "D",
            state = "DESKTOP / PC",
            description = "The x86_64 desktop system. Review PC boot media and host requirements."
        ),
        InstallerChoice(
            id = "anthem",
            title = "DAK ANTHEM",
            mark = "A",
            state = "MOBILE / PHONE",
            description = "The mobile system. An exact device port, signed image and verified recovery path are required."
        ),
        InstallerChoice(
            id = "android",
            title = "ANDROID",
            mark = "◉",
            state = "CURRENT SYSTEM",
            description = "Keep the Android system already installed on this phone."
        ),
        InstallerChoice(
            id = "recovery",
            title = "RECOVERY",
            mark = "↶",
            state = "RESTORE PATH REQUIRED",
            description = "Review the rescue or return-to-stock environment for the exact model and firmware."
        )
    )
    val chosen = choices.first { it.id == selectedId }

    Column(
        modifier = Modifier
            .fillMaxWidth()
            .heightIn(max = 640.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        Card(
            modifier = Modifier.fillMaxWidth(),
            shape = RoundedCornerShape(16.dp),
            border = BorderStroke(1.dp, border),
            colors = CardDefaults.cardColors(containerColor = surface)
        ) {
            Column(
                modifier = Modifier.padding(18.dp),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Text(
                    "DAK / SYSTEM LAUNCHER",
                    color = yellow,
                    fontSize = 9.sp,
                    fontWeight = FontWeight.Bold,
                    letterSpacing = 1.2.sp
                )
                Text(
                    "Two systems.\nOne launch deck.",
                    color = ink,
                    fontSize = 24.sp,
                    lineHeight = 27.sp,
                    fontWeight = FontWeight.Black
                )
                Text(
                    "Select DAK for PC or DAK ANTHEM for mobile. This screen is a local preview until a qualified native boot manager is available.",
                    color = muted,
                    fontSize = 11.sp,
                    lineHeight = 16.sp
                )
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(6.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text("MATTE BLACK", color = muted, fontSize = 8.sp, letterSpacing = 1.sp)
                    Spacer(Modifier.weight(1f))
                    Text("CHALK WHITE", color = muted, fontSize = 8.sp, letterSpacing = 1.sp)
                    Text("·", color = yellow, fontSize = 12.sp)
                    Text("WARM YELLOW", color = yellow, fontSize = 8.sp, letterSpacing = 1.sp)
                }
            }
        }

        Text(
            "CHOOSE A SYSTEM",
            color = muted,
            fontSize = 9.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 1.3.sp
        )

        choices.forEach { choice ->
            val active = choice.id == selectedId
            Card(
                onClick = {
                    selectedId = choice.id
                    notice = choice.title + " selected for review only. The device boot manager is not connected."
                },
                modifier = Modifier.fillMaxWidth(),
                shape = RoundedCornerShape(12.dp),
                border = BorderStroke(1.dp, if (active) yellow else border),
                colors = CardDefaults.cardColors(
                    containerColor = if (active) Color(0xFFFFF4A8) else raised
                )
            ) {
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(14.dp),
                    horizontalArrangement = Arrangement.spacedBy(12.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Card(
                        shape = RoundedCornerShape(9.dp),
                        border = BorderStroke(1.dp, if (active) yellow else border),
                        colors = CardDefaults.cardColors(
                            containerColor = if (active) yellow else Color(0xFFFFFFFF)
                        )
                    ) {
                        Text(
                            choice.mark,
                            modifier = Modifier.padding(horizontal = 12.dp, vertical = 10.dp),
                            color = if (active) Color(0xFF171812) else ink,
                            fontSize = 16.sp,
                            fontWeight = FontWeight.Black
                        )
                    }
                    Column(
                        modifier = Modifier.weight(1f),
                        verticalArrangement = Arrangement.spacedBy(4.dp)
                    ) {
                        Text(
                            choice.title,
                            color = if (active) yellow else ink,
                            fontSize = 13.sp,
                            fontWeight = FontWeight.Bold,
                            letterSpacing = .35.sp
                        )
                        Text(
                            choice.state,
                            color = if (active) yellow else muted,
                            fontSize = 8.sp,
                            fontWeight = FontWeight.Bold,
                            letterSpacing = .8.sp
                        )
                        Text(
                            choice.description,
                            color = muted,
                            fontSize = 10.sp,
                            lineHeight = 14.sp
                        )
                    }
                }
            }
        }

        Card(
            modifier = Modifier.fillMaxWidth(),
            shape = RoundedCornerShape(12.dp),
            border = BorderStroke(1.dp, border),
            colors = CardDefaults.cardColors(containerColor = surface)
        ) {
            Column(
                Modifier.padding(14.dp),
                verticalArrangement = Arrangement.spacedBy(7.dp)
            ) {
                Text("INSTALLATION STATUS", color = yellow, fontSize = 9.sp, fontWeight = FontWeight.Bold)
                Text("NATIVE BOOT MANAGER OFFLINE", color = ink, fontSize = 11.sp, fontWeight = FontWeight.Bold)
                Text(
                    "No device port, verified boot image or hardware writer is connected. Unlock, flash, partition and boot-slot operations are unavailable.",
                    color = muted,
                    fontSize = 10.sp,
                    lineHeight = 15.sp
                )
            }
        }

        Text(notice, color = muted, fontSize = 10.sp, lineHeight = 15.sp)
        Button(
            onClick = {
                notice = chosen.title + " is the current preview selection. No installation or reboot action was performed."
            },
            modifier = Modifier.fillMaxWidth(),
            colors = ButtonDefaults.buttonColors(
                containerColor = yellow,
                contentColor = Color(0xFF11120F)
            )
        ) {
            Text("REVIEW " + chosen.title, fontWeight = FontWeight.Bold, fontSize = 10.sp)
        }
        OutlinedButton(onClick = onBack, modifier = Modifier.fillMaxWidth()) {
            Text("RETURN TO MODULES")
        }
        Spacer(Modifier.height(4.dp))
    }
}
