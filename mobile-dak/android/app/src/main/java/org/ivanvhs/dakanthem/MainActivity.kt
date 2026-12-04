package org.ivanvhs.dakanthem
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.grid.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
private val graphite=Color(0xFF101114);private val panel=Color(0xFF1B1B20);private val signal=Color(0xFFD75B50)
class MainActivity:ComponentActivity(){override fun onCreate(savedInstanceState:Bundle?){super.onCreate(savedInstanceState);setContent{AnthemHome()}}}
@Composable private fun AnthemHome(){var selected by remember{mutableStateOf("HOME")};val apps=listOf("COMMAND","ARCHIVE","SIGNAL","EVIDENCE","TERMINAL","FIELD NOTES","ARSENAL","SETTINGS")
MaterialTheme(colorScheme=darkColorScheme(primary=signal,background=graphite,surface=panel)){Column(Modifier.fillMaxSize().background(graphite).padding(horizontal=22.dp,vertical=26.dp)){Text("IVAN-VHS / DAK ANTHEM",color=signal,fontSize=12.sp,fontWeight=FontWeight.Bold);Spacer(Modifier.height(28.dp));Text(selected,color=Color.White,fontSize=38.sp,fontWeight=FontWeight.Black);Text("MOBILE HOST · PREVIEW BUILD",color=Color.LightGray,fontSize=10.sp);Spacer(Modifier.height(20.dp));Text("SYSTEM SESSION",color=Color.LightGray,fontSize=10.sp);Text("Native service bridge: NOT CONNECTED",color=Color(0xFFD3A45E),fontSize=12.sp);Spacer(Modifier.height(24.dp))
LazyVerticalGrid(columns=GridCells.Fixed(2),verticalArrangement=Arrangement.spacedBy(10.dp),horizontalArrangement=Arrangement.spacedBy(10.dp)){items(apps){name->Card(onClick={selected=name},colors=CardDefaults.cardColors(containerColor=panel),modifier=Modifier.fillMaxWidth().height(84.dp)){Column(Modifier.padding(14.dp),verticalArrangement=Arrangement.Center){Text("＋",color=signal,fontSize=18.sp);Text(name,color=Color.White,fontSize=12.sp,fontWeight=FontWeight.SemiBold)}}}}
Spacer(Modifier.height(16.dp));Text("Capabilities stay unavailable until a trusted DAK host grants them.",color=Color.LightGray,fontSize=11.sp)}}}
