package com.arcadelab.spinwin

import android.app.Application
import android.os.Build
import android.os.Environment
import android.os.Process
import java.io.File
import java.io.FileWriter
import java.io.PrintWriter
import java.io.StringWriter
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

class SpinWinApplication : Application() {
    override fun onCreate() {
        super.onCreate()
        val previousHandler = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { thread, error ->
            try {
                appendJavaCrashReport(thread, error)
            } catch (_: Throwable) {
                // Preserve the original crash even if report writing fails.
            }

            if (previousHandler != null) {
                previousHandler.uncaughtException(thread, error)
            } else {
                Process.killProcess(Process.myPid())
                kotlin.system.exitProcess(10)
            }
        }
    }

    private fun appendJavaCrashReport(thread: Thread, error: Throwable) {
        val preferences = getSharedPreferences("launcher", MODE_PRIVATE)
        val configuredFolder = preferences.getString("game_folder", null)
            ?: getSharedPreferences("MainActivity", MODE_PRIVATE).getString("game_folder", null)
        val gameFolder = configuredFolder?.let(::File)
            ?: File(Environment.getExternalStorageDirectory(), "Download/Spin & Win")

        val stack = StringWriter()
        error.printStackTrace(PrintWriter(stack))
        val timestamp = SimpleDateFormat("yyyy-MM-dd HH:mm:ss.SSS Z", Locale.US).format(Date())
        val version = try {
            packageManager.getPackageInfo(packageName, 0).versionName ?: "unknown"
        } catch (_: Exception) {
            "unknown"
        }
        val report = buildString {
            append("\n=== JAVA/KOTLIN CRASH ===\n")
            append("Time: ").append(timestamp).append('\n')
            append("App version: ").append(version).append('\n')
            append("Android: ").append(Build.VERSION.RELEASE)
                .append(" (API ").append(Build.VERSION.SDK_INT).append(")\n")
            append("ABI: ").append(Build.SUPPORTED_ABIS.joinToString()).append('\n')
            append("Thread: ").append(thread.name).append('\n')
            append(stack.toString()).append('\n')
        }

        val externalReport = File(gameFolder, "crash_report.txt")
        if (!appendTo(externalReport, report)) {
            appendTo(File(filesDir, "crash_report.txt"), report)
        }
    }

    private fun appendTo(file: File, content: String): Boolean {
        return try {
            file.parentFile?.let { if (!it.isDirectory) it.mkdirs() }
            FileWriter(file, true).use { it.write(content) }
            true
        } catch (_: Exception) {
            false
        }
    }
}
