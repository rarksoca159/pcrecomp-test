package com.arcadelab.spinwin

import org.libsdl.app.SDLActivity
import android.content.pm.ActivityInfo
import android.os.Environment
import android.os.Bundle
import android.graphics.Color
import android.graphics.drawable.GradientDrawable
import android.view.Gravity
import android.view.MotionEvent
import android.view.View
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.Button
import java.io.File

/** Runs SpinWin.exe through the reconstructed Win32 HLE runtime. */
class SDLGameActivity : SDLActivity() {
    private var startupKeyboardRequested = false

    private external fun nativeSendVirtualKey(vk: Int, scan: Int, down: Boolean)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        addRtsNumberButtons()
    }

    private fun addRtsNumberButtons() {
        val root = findViewById<FrameLayout>(android.R.id.content)
        val controls = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
            setPadding(dp(5), dp(4), dp(5), dp(4))
            background = GradientDrawable().apply {
                setColor(0x66000000)
                cornerRadius = dp(9).toFloat()
                setStroke(dp(1), 0x99FFFFFF.toInt())
            }
            elevation = dp(8).toFloat()
        }

        val keys = listOf(
            Triple("1", 0x31, 0x02),
            Triple("2", 0x32, 0x03),
            Triple("3", 0x33, 0x04)
        )
        for ((label, vk, scan) in keys) {
            val button = Button(this).apply {
                text = label
                textSize = 18f
                setTextColor(Color.WHITE)
                isAllCaps = false
                minWidth = 0
                minimumWidth = 0
                minHeight = 0
                minimumHeight = 0
                setPadding(0, 0, 0, 0)
                background = GradientDrawable().apply {
                    setColor(0x88333333.toInt())
                    cornerRadius = dp(6).toFloat()
                    setStroke(dp(1), 0xCCFFFFFF.toInt())
                }
                setOnTouchListener { view, event ->
                    when (event.actionMasked) {
                        MotionEvent.ACTION_DOWN -> {
                            nativeSendVirtualKey(vk, scan, true)
                            view.isPressed = true
                            true
                        }
                        MotionEvent.ACTION_UP -> {
                            nativeSendVirtualKey(vk, scan, false)
                            view.isPressed = false
                            view.performClick()
                            true
                        }
                        MotionEvent.ACTION_CANCEL -> {
                            nativeSendVirtualKey(vk, scan, false)
                            view.isPressed = false
                            true
                        }
                        else -> true
                    }
                }
            }
            controls.addView(button, LinearLayout.LayoutParams(dp(46), dp(42)).apply {
                marginStart = dp(3)
                marginEnd = dp(3)
            })
        }

        root.addView(controls, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.WRAP_CONTENT,
            FrameLayout.LayoutParams.WRAP_CONTENT,
            Gravity.TOP or Gravity.CENTER_HORIZONTAL
        ).apply {
            topMargin = dp(10)
        })
    }

    private fun dp(value: Int): Int =
        (value * resources.displayMetrics.density + 0.5f).toInt()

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
