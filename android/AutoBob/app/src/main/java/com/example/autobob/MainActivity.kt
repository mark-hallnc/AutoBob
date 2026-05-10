package com.example.autobob

import android.Manifest
import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothSocket
import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.content.ContextCompat
import kotlinx.coroutines.*
import java.io.IOException
import java.io.InputStream
import java.io.OutputStream
import java.util.*

class MainActivity : ComponentActivity() {

    private val sppUuid: UUID = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB")
    private var bluetoothSocket: BluetoothSocket? = null
    private var outputStream: OutputStream? = null
    private var inputStream: InputStream? = null
    
    private val scope = CoroutineScope(Dispatchers.Main + Job())
    private var readJob: Job? = null

    // UI State
    private var connectionStatus by mutableStateOf("Disconnected")
    private var isConnected by mutableStateOf(false)
    private var depth by mutableStateOf(0.0f)
    private val logMessages = mutableStateListOf<String>()

    private val FEET_PER_SECOND = 1.0f

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            MaterialTheme {
                AutoBobApp()
            }
        }
    }

    @Composable
    fun AutoBobApp() {
        var hasPermissions by remember { mutableStateOf(checkBluetoothPermissions()) }
        val launcher = rememberLauncherForActivityResult(
            ActivityResultContracts.RequestMultiplePermissions()
        ) { permissions ->
            hasPermissions = permissions.values.all { it }
        }

        LaunchedEffect(Unit) {
            if (!hasPermissions) {
                val permissions = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
                    arrayOf(
                        Manifest.permission.BLUETOOTH_SCAN,
                        Manifest.permission.BLUETOOTH_CONNECT
                    )
                } else {
                    arrayOf(
                        Manifest.permission.BLUETOOTH,
                        Manifest.permission.BLUETOOTH_ADMIN,
                        Manifest.permission.ACCESS_FINE_LOCATION
                    )
                }
                launcher.launch(permissions)
            }
        }

        Surface(modifier = Modifier.fillMaxSize(), color = MaterialTheme.colorScheme.background) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(16.dp),
                horizontalAlignment = Alignment.CenterHorizontally
            ) {
                Text(
                    text = "AutoBob",
                    fontSize = 32.sp,
                    fontWeight = FontWeight.Bold,
                    color = MaterialTheme.colorScheme.primary
                )
                Spacer(modifier = Modifier.height(8.dp))
                
                StatusBadge(connectionStatus)
                
                Spacer(modifier = Modifier.height(16.dp))

                // Depth Readout
                Text(
                    text = "Depth: ${"%.1f".format(depth)} ft",
                    fontSize = 48.sp,
                    fontWeight = FontWeight.ExtraBold,
                    color = MaterialTheme.colorScheme.onSurface
                )
                Text(
                    text = "Estimated depth - calibrate when bait is reeled in",
                    fontSize = 12.sp,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                
                Spacer(modifier = Modifier.height(8.dp))
                
                Button(
                    onClick = { 
                        depth = 0.0f
                        sendCommand("CALIBRATE")
                    },
                    colors = ButtonDefaults.buttonColors(containerColor = MaterialTheme.colorScheme.secondary),
                    modifier = Modifier.padding(horizontal = 32.dp)
                ) {
                    Text("Calibrate / Zero")
                }

                Spacer(modifier = Modifier.height(16.dp))

                Button(
                    onClick = { 
                        if (!isConnected && connectionStatus != "Connecting") {
                            connectToESP32() 
                        } else {
                            disconnect() 
                        }
                    },
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(if (!isConnected && connectionStatus != "Connecting") "Connect" else "Disconnect")
                }

                Spacer(modifier = Modifier.height(32.dp))

                // UP Button
                var isUpPressed by remember { mutableStateOf(false) }
                HoldButton(
                    text = "UP",
                    onHold = { sendCommand("UP") },
                    onRelease = { sendCommand("STOP") },
                    onPressChange = { isUpPressed = it },
                    enabled = isConnected,
                    modifier = Modifier.fillMaxWidth().height(100.dp)
                )

                Spacer(modifier = Modifier.height(16.dp))

                // DOWN Button
                var isDownPressed by remember { mutableStateOf(false) }
                HoldButton(
                    text = "DOWN",
                    onHold = { sendCommand("DOWN") },
                    onRelease = { sendCommand("STOP") },
                    onPressChange = { isDownPressed = it },
                    enabled = isConnected,
                    modifier = Modifier.fillMaxWidth().height(100.dp)
                )

                // Depth counter loop
                LaunchedEffect(isUpPressed, isDownPressed) {
                    if (isUpPressed || isDownPressed) {
                        while (isActive) {
                            if (isUpPressed) {
                                depth = (depth - (FEET_PER_SECOND * 0.035f)).coerceAtLeast(0.0f)
                            } else if (isDownPressed) {
                                depth += (FEET_PER_SECOND * 0.035f)
                            }
                            delay(100)
                        }
                    }
                }

                Spacer(modifier = Modifier.height(16.dp))

                Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(16.dp)) {
                    Button(
                        onClick = { sendCommand("STOP") },
                        modifier = Modifier.weight(1f).height(60.dp),
                        colors = ButtonDefaults.buttonColors(containerColor = Color(0xFFD32F2F)),
                        enabled = isConnected
                    ) {
                        Text("STOP", fontWeight = FontWeight.Bold)
                    }
                    Button(
                        onClick = { sendCommand("STATUS") },
                        modifier = Modifier.weight(1f).height(60.dp),
                        enabled = isConnected
                    ) {
                        Text("STATUS")
                    }
                }

                Spacer(modifier = Modifier.height(32.dp))

                Text(text = "Response Log:", style = MaterialTheme.typography.labelLarge, modifier = Modifier.align(Alignment.Start))
                Spacer(modifier = Modifier.height(4.dp))
                LogView(logMessages, modifier = Modifier.weight(1f))
            }
        }
    }

    @Composable
    fun StatusBadge(status: String) {
        val color = when (status) {
            "Connected" -> Color(0xFF4CAF50)
            "Connecting" -> Color(0xFFFFC107)
            "Error" -> Color(0xFFF44336)
            else -> Color.Gray
        }
        Surface(
            color = color.copy(alpha = 0.2f),
            shape = MaterialTheme.shapes.small,
            border = androidx.compose.foundation.BorderStroke(1.dp, color)
        ) {
            Text(
                text = status,
                modifier = Modifier.padding(horizontal = 12.dp, vertical = 4.dp),
                color = color,
                fontWeight = FontWeight.Medium
            )
        }
    }

    @Composable
    fun HoldButton(
        text: String,
        onHold: () -> Unit,
        onRelease: () -> Unit,
        onPressChange: (Boolean) -> Unit = {},
        enabled: Boolean,
        modifier: Modifier = Modifier
    ) {
        val interactionSource = remember { MutableInteractionSource() }
        val isPressed by interactionSource.collectIsPressedAsState()

        LaunchedEffect(isPressed) {
            onPressChange(isPressed)
        }

        // Handle the repeating hold logic
        LaunchedEffect(isPressed, enabled) {
            if (isPressed && enabled) {
                while (isActive) {
                    onHold()
                    delay(150)
                }
            }
        }

        // Handle the release event exactly once
        var wasPressed by remember { mutableStateOf(false) }
        LaunchedEffect(isPressed) {
            if (wasPressed && !isPressed) {
                onRelease()
            }
            wasPressed = isPressed
        }

        Button(
            onClick = { /* No-op, we use interactionSource */ },
            enabled = enabled,
            interactionSource = interactionSource,
            modifier = modifier
        ) {
            Text(text, fontSize = 28.sp, fontWeight = FontWeight.Bold)
        }
    }

    @Composable
    fun LogView(messages: List<String>, modifier: Modifier = Modifier) {
        val listState = rememberLazyListState()
        LaunchedEffect(messages.size) {
            if (messages.isNotEmpty()) {
                listState.animateScrollToItem(messages.size - 1)
            }
        }
        Surface(
            modifier = modifier.fillMaxWidth(),
            color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
            shape = MaterialTheme.shapes.medium
        ) {
            LazyColumn(
                state = listState,
                modifier = Modifier.padding(8.dp).fillMaxSize()
            ) {
                items(messages) { msg ->
                    Text(text = msg, fontSize = 13.sp, fontFamily = androidx.compose.ui.text.font.FontFamily.Monospace)
                }
            }
        }
    }

    private fun checkBluetoothPermissions(): Boolean {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            ContextCompat.checkSelfPermission(this, Manifest.permission.BLUETOOTH_SCAN) == PackageManager.PERMISSION_GRANTED &&
            ContextCompat.checkSelfPermission(this, Manifest.permission.BLUETOOTH_CONNECT) == PackageManager.PERMISSION_GRANTED
        } else {
            ContextCompat.checkSelfPermission(this, Manifest.permission.BLUETOOTH) == PackageManager.PERMISSION_GRANTED &&
            ContextCompat.checkSelfPermission(this, Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED
        }
    }

    @SuppressLint("MissingPermission")
    private fun connectToESP32() {
        val bluetoothManager = getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager
        val adapter = bluetoothManager.adapter
        if (adapter == null || !adapter.isEnabled) {
            Toast.makeText(this, "Bluetooth not enabled", Toast.LENGTH_SHORT).show()
            return
        }

        val pairedDevices: Set<BluetoothDevice> = adapter.bondedDevices
        val esp32Device = pairedDevices.find { it.name == "AutoBob-ESP32" }

        if (esp32Device == null) {
            addLog("Error: Pair with AutoBob-ESP32 first")
            return
        }

        connectionStatus = "Connecting"
        addLog("Connecting to ${esp32Device.name}...")

        scope.launch(Dispatchers.IO) {
            try {
                bluetoothSocket = esp32Device.createRfcommSocketToServiceRecord(sppUuid)
                bluetoothSocket?.connect()
                outputStream = bluetoothSocket?.outputStream
                inputStream = bluetoothSocket?.inputStream
                
                withContext(Dispatchers.Main) {
                    connectionStatus = "Connected"
                    isConnected = true
                    addLog("Connected!")
                    startReading()
                }
            } catch (e: IOException) {
                withContext(Dispatchers.Main) {
                    connectionStatus = "Error"
                    isConnected = false
                    addLog("Connection failed: ${e.message}")
                    cleanup()
                }
            }
        }
    }

    private fun startReading() {
        readJob?.cancel()
        readJob = scope.launch(Dispatchers.IO) {
            val buffer = ByteArray(1024)
            while (isActive) {
                try {
                    val bytes = inputStream?.read(buffer) ?: -1
                    if (bytes > 0) {
                        val message = String(buffer, 0, bytes)
                        withContext(Dispatchers.Main) {
                            val msgTrimmed = message.trim()
                            addLog("RX: $msgTrimmed")
                            if (msgTrimmed.contains("CALIBRATE: ZERO")) {
                                depth = 0.0f
                            }
                        }
                    } else if (bytes == -1) {
                        throw IOException("Stream closed")
                    }
                } catch (e: IOException) {
                    withContext(Dispatchers.Main) {
                        if (connectionStatus != "Disconnected") {
                            addLog("Connection lost")
                            cleanup()
                        }
                    }
                    break
                }
            }
        }
    }

    private fun sendCommand(command: String) {
        if (!isConnected) return
        
        scope.launch(Dispatchers.IO) {
            try {
                outputStream?.write((command + "\n").toByteArray())
                outputStream?.flush()
                withContext(Dispatchers.Main) {
                    addLog("Sent: $command")
                }
            } catch (e: IOException) {
                withContext(Dispatchers.Main) {
                    addLog("Send failed: ${e.message}")
                    cleanup()
                }
            }
        }
    }

    private fun disconnect() {
        scope.launch(Dispatchers.IO) {
            try {
                if (isConnected) {
                    outputStream?.write("STOP\n".toByteArray())
                    outputStream?.flush()
                }
            } catch (e: Exception) {}
            withContext(Dispatchers.Main) {
                cleanup()
            }
        }
    }

    private fun cleanup() {
        connectionStatus = "Disconnected"
        isConnected = false
        readJob?.cancel()
        try {
            bluetoothSocket?.close()
        } catch (e: IOException) {
            e.printStackTrace()
        }
        bluetoothSocket = null
        outputStream = null
        inputStream = null
    }

    private fun addLog(msg: String) {
        logMessages.add(msg)
        if (logMessages.size > 100) logMessages.removeAt(0)
    }

    override fun onPause() {
        super.onPause()
        if (isConnected) {
            sendCommand("STOP")
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        cleanup()
        scope.cancel()
    }
}
