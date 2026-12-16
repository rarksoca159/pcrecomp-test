package com.arcadelab.spinwin

import org.libsdl.app.SDLActivity
import android.content.pm.ActivityInfo
import android.os.Environment
import java.io.File

/** Runs SpinWin.exe through the reconstructed Win32 HLE runtime. */
class SDLGameActivity : SDLActivity() {
    private var startupKeyboardRequested = false

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus && !startupKeyboardRequested) {
            startupKeyboardRequested = true
            window.decorView.postDelayed({
                if (!isFinishing && hasWindowFocus()) showTextInput(0, 0, 1, 1)
            }, 700)
        }
    }

    override fun setOrientationBis(w: Int, h: Int, resizable: Boolean, hint: String) {
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
    }

    protected override fun getLibraries(): Array<String> = arrayOf("spinwin_android")

    protected override fun getArguments(): Array<String> {
        val directory = intent.getStringExtra("game_dir")
            ?: File(Environment.getExternalStorageDirectory(), "Download/Spin & Win").absolutePath
        val privateCrashReport = File(filesDir, "crash_report.txt").absolutePath
        return arrayOf(directory, privateCrashReport)
    }
}
