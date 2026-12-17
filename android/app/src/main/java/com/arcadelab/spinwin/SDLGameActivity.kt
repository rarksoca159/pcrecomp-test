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
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(6), dp(5), dp(6), dp(5))
            background = GradientDrawable().apply {
                setColor(0xCC101318.toInt())
                cornerRadius = dp(10).toFloat()
                setStroke(dp(1), 0x99FFFFFF.toInt())
            }
            elevation = dp(10).toFloat()
            visibility = View.GONE
        }

        fun addKeyRow(keys: List<Triple<String, Int, Int>>, height: Int = 39) {
            val row = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER
            }
            for ((label, vk, scan) in keys) {
                val key = Button(this).apply {
                    text = label
                    textSize = if (label.length > 1) 11f else 15f
                    setTextColor(Color.WHITE)
                    isAllCaps = false
                    minWidth = 0
                    minimumWidth = 0
                    minHeight = 0
                    minimumHeight = 0
                    setPadding(dp(1), 0, dp(1), 0)
                    background = GradientDrawable().apply {
                        setColor(0xFF343A44.toInt())
                        cornerRadius = dp(5).toFloat()
                        setStroke(dp(1), 0x887F8998.toInt())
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
                val weight = if (label == "SPACE") 5f else if (label.length > 1) 1.5f else 1f
                row.addView(key, LinearLayout.LayoutParams(0, dp(height), weight).apply {
                    marginStart = dp(2)
                    marginEnd = dp(2)
                    bottomMargin = dp(3)
                })
            }
            panel.addView(row)
        }

        fun key(label: String, vk: Int, scan: Int) = Triple(label, vk, scan)
        addKeyRow(listOf(
            key("1",0x31,0x02), key("2",0x32,0x03), key("3",0x33,0x04),
            key("4",0x34,0x05), key("5",0x35,0x06), key("6",0x36,0x07),
            key("7",0x37,0x08), key("8",0x38,0x09), key("9",0x39,0x0A),
            key("0",0x30,0x0B), key("-",0xBD,0x0C), key("⌫",0x08,0x0E)
        ))
        addKeyRow(listOf(
            key("Q",0x51,0x10), key("W",0x57,0x11), key("E",0x45,0x12),
            key("R",0x52,0x13), key("T",0x54,0x14), key("Y",0x59,0x15),
            key("U",0x55,0x16), key("I",0x49,0x17), key("O",0x4F,0x18),
            key("P",0x50,0x19)
        ))
        addKeyRow(listOf(
            key("A",0x41,0x1E), key("S",0x53,0x1F), key("D",0x44,0x20),
            key("F",0x46,0x21), key("G",0x47,0x22), key("H",0x48,0x23),
            key("J",0x4A,0x24), key("K",0x4B,0x25), key("L",0x4C,0x26),
            key("ENTER",0x0D,0x1C)
        ))
        addKeyRow(listOf(
            key("SHIFT",0xA0,0x2A), key("Z",0x5A,0x2C), key("X",0x58,0x2D),
            key("C",0x43,0x2E), key("V",0x56,0x2F), key("B",0x42,0x30),
            key("N",0x4E,0x31), key("M",0x4D,0x32), key(".",0xBE,0x34),
            key("TAB",0x09,0x0F)
        ))
        addKeyRow(listOf(
            key("ESC",0x1B,0x01), key("CTRL",0xA2,0x1D),
            key("SPACE",0x20,0x39), key("ALT",0xA4,0x38),
            key("←",0x25,0x4B), key("→",0x27,0x4D)
        ), 36)

        val toggle = Button(this).apply {
            text = "ABC"
            textSize = 13f
            setTextColor(Color.WHITE)
            isAllCaps = false
            background = GradientDrawable().apply {
                setColor(0xCC202832.toInt())
                cornerRadius = dp(7).toFloat()
                setStroke(dp(1), 0xCCFFFFFF.toInt())
            }
            setOnClickListener {
                panel.visibility = if (panel.visibility == View.VISIBLE) View.GONE else View.VISIBLE
                text = if (panel.visibility == View.VISIBLE) "HIDE" else "ABC"
            }
        }
        root.addView(panel, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.WRAP_CONTENT,
            Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL
        ).apply {
            leftMargin = dp(8)
            rightMargin = dp(8)
            bottomMargin = dp(8)
        })
        root.addView(toggle, FrameLayout.LayoutParams(dp(58), dp(38),
            Gravity.TOP or Gravity.END).apply {
            topMargin = dp(8)
            rightMargin = dp(8)
        })
    }

    private fun dp(value: Int): Int =
        (value * resources.displayMetrics.density + 0.5f).toInt()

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
