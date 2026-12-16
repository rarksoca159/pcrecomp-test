package com.arcadelab.spinwin

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Environment
import android.provider.DocumentsContract
import android.provider.Settings
import android.view.Gravity
import android.widget.Button
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.result.contract.ActivityResultContracts
import java.io.File
import java.io.FileOutputStream

class MainActivity : ComponentActivity() {
    private lateinit var status: TextView
    private lateinit var playButton: Button
    private lateinit var exportSaveButton: Button

    private val defaultGameDir by lazy {
        File(Environment.getExternalStorageDirectory(), "Download/Spin & Win")
    }
    private var selectedGameDir: File? = null
    private val gameDir: File get() = selectedGameDir ?: defaultGameDir
    private val saveFile: File get() = File(gameDir, "settings.bin")

    private val storageSettings = registerForActivityResult(
        ActivityResultContracts.StartActivityForResult()
    ) { refreshStatus() }

    private val folderPicker = registerForActivityResult(
        ActivityResultContracts.OpenDocumentTree()
    ) { uri: Uri? ->
        if (uri != null) {
            val folder = treeUriToFile(uri)
            if (folder == null || !folder.isDirectory) {
                status.text = "Choose a folder on this device's shared internal storage."
            } else {
                selectedGameDir = folder
                getPreferences(MODE_PRIVATE).edit()
                    .putString("game_folder", folder.absolutePath).apply()
                refreshStatus()
            }
        }
    }

    private val importSavePicker = registerForActivityResult(
        ActivityResultContracts.OpenDocument()
    ) { uri: Uri? ->
        if (uri != null) {
            try {
                ensureGameDir()
                contentResolver.openInputStream(uri)?.use { input ->
                    FileOutputStream(saveFile).use { output -> input.copyTo(output) }
                } ?: error("Cannot read selected save file")
                status.text = "Save file imported as settings.bin."
                refreshSaveButton()
            } catch (e: Exception) {
                status.text = "Save import failed: ${e.message ?: "unknown error"}"
            }
        }
    }

    private val exportSavePicker = registerForActivityResult(
        ActivityResultContracts.CreateDocument("application/octet-stream")
    ) { uri: Uri? ->
        if (uri != null) {
            try {
                if (!saveFile.isFile) error("settings.bin was not found.")
                contentResolver.openOutputStream(uri, "wt")?.use { output ->
                    saveFile.inputStream().use { input -> input.copyTo(output) }
                } ?: error("Cannot write selected destination")
                status.text = "settings.bin exported."
            } catch (e: Exception) {
                status.text = "Save export failed: ${e.message ?: "unknown error"}"
            }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        getPreferences(MODE_PRIVATE).getString("game_folder", null)?.let {
            selectedGameDir = File(it)
        }
        System.loadLibrary("spinwin_android")
        buildScreen()
        refreshStatus()
    }

    override fun onResume() {
        super.onResume()
        if (::status.isInitialized && ::playButton.isInitialized) refreshStatus()
    }

    private fun buildScreen() {
        val layout = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(28, 24, 28, 24)
            setBackgroundColor(0xFF601010.toInt())
        }
        layout.addView(TextView(this).apply {
            text = "SPIN & WIN"
            textSize = 34f
            setTextColor(0xFFFFE0E0.toInt())
            gravity = Gravity.CENTER
        })
        layout.addView(TextView(this).apply {
            text = "Arcade Lab • Android port"
            textSize = 16f
            setTextColor(0xFFFFC8C8.toInt())
            gravity = Gravity.CENTER
            setPadding(0, 8, 0, 20)
        })
        layout.addView(Button(this).apply {
            text = "ALLOW ALL FILES ACCESS"
            setOnClickListener { requestStorageAccess() }
        })
        layout.addView(Button(this).apply {
            text = "USE DEFAULT DOWNLOAD FOLDER"
            setOnClickListener {
                selectedGameDir = null
                getPreferences(MODE_PRIVATE).edit().remove("game_folder").apply()
                refreshStatus()
            }
        })
        layout.addView(Button(this).apply {
            text = "SELECT GAME FOLDER"
            setOnClickListener {
                if (hasStorageAccess()) folderPicker.launch(null) else requestStorageAccess()
            }
        })
        layout.addView(Button(this).apply {
            text = "IMPORT SAVE FILE (settings.bin)"
            setOnClickListener {
                if (hasStorageAccess()) importSavePicker.launch(arrayOf("*/*"))
                else requestStorageAccess()
            }
        })
        exportSaveButton = Button(this).apply {
            text = "EXPORT SAVE FILE (settings.bin)"
            isEnabled = saveFile.isFile
            setOnClickListener {
                if (saveFile.isFile) exportSavePicker.launch("settings.bin")
                else Toast.makeText(this@MainActivity, "No settings.bin save file found.", Toast.LENGTH_LONG).show()
            }
        }
        layout.addView(exportSaveButton)
        playButton = Button(this).apply {
            text = "PLAY SPIN & WIN"
            isEnabled = false
            setOnClickListener {
                startActivity(Intent(this@MainActivity, SDLGameActivity::class.java)
                    .putExtra("game_dir", gameDir.absolutePath))
            }
        }
        layout.addView(playButton)
        status = TextView(this).apply {
            textSize = 14f
            setTextColor(0xFFFFE0E0.toInt())
            gravity = Gravity.CENTER
            setPadding(0, 18, 0, 0)
        }
        layout.addView(status)
        setContentView(layout)
    }

    private fun refreshStatus() {
        val access = hasStorageAccess()
        if (access && !gameDir.isDirectory) gameDir.mkdirs()
        val valid = access && File(gameDir, "SpinWin.exe").isFile &&
            File(gameDir, "Graphics").isDirectory && File(gameDir, "Audio").isDirectory
        playButton.isEnabled = valid
        refreshSaveButton()
        status.text = when {
            !access -> "Allow all files access to use shared storage."
            valid -> "Game files ready in:\n${gameDir.absolutePath}"
            else -> "Place SpinWin.exe, Graphics, and Audio in:\n${gameDir.absolutePath}"
        }
    }

    private fun refreshSaveButton() {
        if (::exportSaveButton.isInitialized) exportSaveButton.isEnabled = saveFile.isFile
    }

    private fun ensureGameDir() {
        if (!gameDir.isDirectory && !gameDir.mkdirs()) error("Cannot create game folder: ${gameDir.absolutePath}")
    }

    private fun hasStorageAccess(): Boolean =
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            Environment.isExternalStorageManager()
        } else {
            checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) ==
                PackageManager.PERMISSION_GRANTED
        }

    private fun requestStorageAccess() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try {
                val intent = Intent(
                    Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                    Uri.parse("package:$packageName")
                )
                storageSettings.launch(intent)
            } catch (_: Exception) {
                storageSettings.launch(Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION))
            }
        } else {
            requestPermissions(
                arrayOf(Manifest.permission.READ_EXTERNAL_STORAGE, Manifest.permission.WRITE_EXTERNAL_STORAGE),
                12
            )
        }
    }

    override fun onRequestPermissionsResult(
        requestCode: Int, permissions: Array<out String>, grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == 12) refreshStatus()
    }

    private fun treeUriToFile(tree: Uri): File? {
        val documentId = try {
            DocumentsContract.getTreeDocumentId(tree)
        } catch (_: IllegalArgumentException) {
            return null
        }
        if (tree.authority == "com.android.providers.downloads.documents") {
            return if (documentId.startsWith("raw:")) File(documentId.removePrefix("raw:")) else null
        }
        if (tree.authority != "com.android.externalstorage.documents") return null
        val colon = documentId.indexOf(':')
        if (colon < 0) return null
        val volume = documentId.substring(0, colon)
        val relative = documentId.substring(colon + 1)
        val base = when {
            volume.equals("primary", ignoreCase = true) -> Environment.getExternalStorageDirectory()
            volume.equals("home", ignoreCase = true) ->
                File(Environment.getExternalStorageDirectory(), "Documents")
            else -> File("/storage", volume)
        }
        return if (relative.isEmpty()) base else File(base, relative)
    }
}
