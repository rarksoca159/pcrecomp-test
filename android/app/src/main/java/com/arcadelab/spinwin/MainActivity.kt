package com.arcadelab.spinwin

import android.Manifest
import android.app.AlertDialog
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
import android.widget.ScrollView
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
    private lateinit var crashReportButton: Button

    private val defaultGameDir by lazy {
        File(Environment.getExternalStorageDirectory(), "Download/Spin & Win")
    }
    private var selectedGameDir: File? = null
    private val gameDir: File get() = selectedGameDir ?: defaultGameDir
    private val saveFile: File get() = File(gameDir, "settings.bin")

    private val storageSettings = registerForActivityResult(
        ActivityResultContracts.StartActivityForResult()
    ) { refreshStatus() }

    private val legacyStoragePermissions = registerForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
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
                getSharedPreferences("launcher", MODE_PRIVATE).edit()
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
        val launcherPreferences = getSharedPreferences("launcher", MODE_PRIVATE)
        val savedFolder = launcherPreferences.getString("game_folder", null)
            ?: getPreferences(MODE_PRIVATE).getString("game_folder", null)?.also {
                launcherPreferences.edit().putString("game_folder", it).apply()
            }
        savedFolder?.let { selectedGameDir = File(it) }
        System.loadLibrary("spinwin_android")
        buildScreen()
        refreshStatus()
    }

    override fun onResume() {
        super.onResume()
        if (::status.isInitialized && ::playButton.isInitialized) refreshStatus()
    }

    private fun buildScreen() {
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.TOP or Gravity.CENTER_HORIZONTAL
            setPadding(24, 28, 24, 28)
            setBackgroundColor(0xFF601010.toInt())
        }

        content.addView(TextView(this).apply {
            text = "SPIN & WIN"
            textSize = 34f
            setTextColor(0xFFFFE0E0.toInt())
            gravity = Gravity.CENTER
        }, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ))

        content.addView(TextView(this).apply {
            text = "Arcade Lab • Android port"
            textSize = 16f
            setTextColor(0xFFFFC8C8.toInt())
            gravity = Gravity.CENTER
            setPadding(0, 8, 0, 24)
        }, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ))

        fun addLauncherButton(button: Button) {
            content.addView(button, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply {
                bottomMargin = 12
            })
        }

        addLauncherButton(Button(this).apply {
            text = "ALLOW ALL FILES ACCESS"
            setOnClickListener { requestStorageAccess() }
        })
        addLauncherButton(Button(this).apply {
            text = "USE DEFAULT DOWNLOAD FOLDER"
            setOnClickListener {
                selectedGameDir = null
                getSharedPreferences("launcher", MODE_PRIVATE).edit().remove("game_folder").apply()
                refreshStatus()
            }
        })
        addLauncherButton(Button(this).apply {
            text = "SELECT GAME FOLDER"
            setOnClickListener {
                if (hasStorageAccess()) folderPicker.launch(null) else requestStorageAccess()
            }
        })
        addLauncherButton(Button(this).apply {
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
        addLauncherButton(exportSaveButton)

        crashReportButton = Button(this).apply {
            text = "VIEW CRASH REPORT"
            isEnabled = findCrashReport() != null
            setOnClickListener { showCrashReport() }
        }
        addLauncherButton(crashReportButton)

        playButton = Button(this).apply {
            text = "PLAY SPIN & WIN"
            isEnabled = false
            setOnClickListener {
                startActivity(Intent(this@MainActivity, SDLGameActivity::class.java)
                    .putExtra("game_dir", gameDir.absolutePath))
            }
        }
        addLauncherButton(playButton)

        status = TextView(this).apply {
            textSize = 14f
            setTextColor(0xFFFFE0E0.toInt())
            gravity = Gravity.CENTER
            setPadding(0, 10, 0, 18)
        }
        content.addView(status, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ))

        val scroll = ScrollView(this).apply {
            isFillViewport = true
            isVerticalScrollBarEnabled = true
            addView(content, ScrollView.LayoutParams(
                ScrollView.LayoutParams.MATCH_PARENT,
                ScrollView.LayoutParams.WRAP_CONTENT
            ))
        }
        setContentView(scroll)
    }

    private fun refreshStatus() {
        val access = hasStorageAccess()
        if (access && !gameDir.isDirectory) gameDir.mkdirs()
        val valid = access && File(gameDir, "SpinWin.exe").isFile &&
            File(gameDir, "Graphics").isDirectory && File(gameDir, "Audio").isDirectory
        playButton.isEnabled = valid
        refreshSaveButton()
        refreshCrashReportButton()
        status.text = when {
            !access -> "Allow all files access to use shared storage."
            valid -> "Game files ready in:\n${gameDir.absolutePath}"
            else -> "Place SpinWin.exe, Graphics, and Audio in:\n${gameDir.absolutePath}"
        }
    }

    private fun refreshSaveButton() {
        if (::exportSaveButton.isInitialized) exportSaveButton.isEnabled = saveFile.isFile
    }

    private fun refreshCrashReportButton() {
        if (::crashReportButton.isInitialized) {
            crashReportButton.isEnabled = findCrashReport() != null
        }
    }

    private fun findCrashReport(): File? =
        listOf(File(gameDir, "crash_report.txt"), File(filesDir, "crash_report.txt"))
            .filter { it.isFile }
            .maxByOrNull { it.lastModified() }

    private fun showCrashReport() {
        val reportFile = findCrashReport()
        if (reportFile == null) {
            Toast.makeText(this, "No crash report has been recorded.", Toast.LENGTH_LONG).show()
            refreshCrashReportButton()
            return
        }
        val report = try {
            reportFile.readText()
        } catch (e: Exception) {
            "Could not read crash report: ${e.message ?: "unknown error"}"
        }
        val reportView = TextView(this).apply {
            text = report
            textSize = 12f
            setTextIsSelectable(true)
            setPadding(28, 20, 28, 20)
        }
        val scroll = ScrollView(this).apply { addView(reportView) }
        AlertDialog.Builder(this)
            .setTitle("Spin & Win crash report")
            .setView(scroll)
            .setNeutralButton("SHARE") { _, _ ->
                val share = Intent(Intent.ACTION_SEND).apply {
                    type = "text/plain"
                    putExtra(Intent.EXTRA_SUBJECT, "Spin & Win crash report")
                    putExtra(Intent.EXTRA_TEXT, report)
                }
                startActivity(Intent.createChooser(share, "Share crash report"))
            }
            .setPositiveButton("CLOSE", null)
            .show()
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
            legacyStoragePermissions.launch(
                arrayOf(Manifest.permission.READ_EXTERNAL_STORAGE, Manifest.permission.WRITE_EXTERNAL_STORAGE)
            )
        }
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
