package com.arqui.chromakey

import android.Manifest
import android.annotation.SuppressLint
import android.content.ClipData
import android.content.ClipboardManager
import android.content.ContentValues
import android.content.Context
import android.content.pm.PackageManager
import android.content.res.ColorStateList
import android.graphics.*
import android.graphics.drawable.*
import android.net.Uri
import android.os.*
import android.provider.MediaStore
import android.util.AttributeSet
import android.util.Size
import android.view.Gravity
import android.view.MotionEvent
import android.view.View
import android.widget.*
import androidx.activity.OnBackPressedCallback
import androidx.activity.result.contract.ActivityResultContracts
import androidx.appcompat.app.AppCompatActivity
import androidx.appcompat.widget.AppCompatButton
import androidx.appcompat.widget.AppCompatSeekBar
import androidx.camera.core.CameraSelector
import androidx.camera.core.ImageAnalysis
import androidx.camera.core.ImageProxy
import androidx.camera.core.resolutionselector.ResolutionSelector
import androidx.camera.core.resolutionselector.ResolutionStrategy
import androidx.camera.lifecycle.ProcessCameraProvider
import androidx.core.content.ContextCompat
import com.arqui.chromakey.databinding.ActivityMainBinding
import java.io.File
import java.io.FileOutputStream
import java.io.OutputStream
import java.nio.ByteBuffer
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.concurrent.Executors

// ============================================================================
// COMPONENTES VISUALES ÓPTICOS (Mira C0, Regla graduada, Gráfico Canvas)
// ============================================================================

class OpticalReticleView @JvmOverloads constructor(c: Context, a: AttributeSet? = null, d: Int = 0) : View(c, a, d) {
    private val dp = resources.displayMetrics.density
    private val glow = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.STROKE; strokeWidth = 3.5f * dp; color = 0x4638BDF8 }
    private val ring = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.STROKE; strokeWidth = 1.5f * dp; color = 0xFF38BDF8.toInt() }
    private val fill = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.STROKE; strokeWidth = 4f * dp; color = 0xFF00B140.toInt() }
    fun setTargetColor(c: Int) { fill.color = c; invalidate() }
    override fun onDraw(canvas: Canvas) {
        val cx = width * 0.5f; val cy = height * 0.5f; val r = minOf(cx, cy) - 4f * dp
        if (r <= 0f) return
        canvas.drawCircle(cx, cy, r * 0.86f, glow); canvas.drawCircle(cx, cy, r * 0.86f, ring)
        canvas.drawCircle(cx, cy, r * 0.60f, fill)
        val t = r * 0.66f
        canvas.drawLines(floatArrayOf(cx, cy - r, cx, cy - t, cx, cy + t, cx, cy + r, cx - r, cy, cx - t, cy, cx + t, cy, cx + r, cy), ring)
    }
}

class RulerSeekBar @JvmOverloads constructor(c: Context, a: AttributeSet? = null, d: Int = androidx.appcompat.R.attr.seekBarStyle) : AppCompatSeekBar(c, a, d) {
    private val dp = resources.displayMetrics.density
    private val pOff = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xFF263345.toInt(); strokeWidth = 2f * dp }
    private val pOn = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xFF38BDF8.toInt(); strokeWidth = 2.5f * dp }
    private val pTick = Paint(Paint.ANTI_ALIAS_FLAG).apply { strokeWidth = 1f * dp }
    private val rect = RectF()
    init { progressDrawable = ColorDrawable(0); thumb = ColorDrawable(0); splitTrack = false; setPadding((10 * dp).toInt(), paddingTop, (10 * dp).toInt(), paddingBottom) }
    @Synchronized override fun onDraw(canvas: Canvas) {
        val l = paddingLeft.toFloat(); val r = (width - paddingRight).toFloat(); val w = (r - l).coerceAtLeast(1f); val cy = height * 0.58f
        val x = l + (progress.toFloat() / max.coerceAtLeast(1)).coerceIn(0f, 1f) * w
        for (i in 0..40) {
            val tx = l + (i / 40f) * w
            val h = when { i % 10 == 0 -> 9f * dp; i % 5 == 0 -> 6f * dp; else -> 3.5f * dp }
            pTick.color = if (tx <= x) 0xD838BDF8.toInt() else 0xFF475569.toInt()
            canvas.drawLine(tx, cy - h, tx, cy - 1.5f * dp, pTick)
        }
        canvas.drawLine(l, cy, r, cy, pOff); if (x > l) canvas.drawLine(l, cy, x, cy, pOn)
        pTick.color = 0x5038BDF8; rect.set(x - 4 * dp, cy - 7.5f * dp, x + 4 * dp, cy + 7.5f * dp); canvas.drawRoundRect(rect, 3 * dp, 3 * dp, pTick)
        rect.set(x - 2 * dp, cy - 6.5f * dp, x + 2 * dp, cy + 6.5f * dp); canvas.drawRoundRect(rect, 2 * dp, 2 * dp, pOn)
    }
}

class BenchmarkChartView @JvmOverloads constructor(c: Context, a: AttributeSet? = null, d: Int = 0) : View(c, a, d) {
    data class ModeMetric(val label: String, val ms: Double, val speedup: Double, val accent: Boolean)
    private val dp = resources.displayMetrics.density
    private var title = "Presiona 'Ejecutar Evaluación C++'"
    private var data: List<ModeMetric> = emptyList()
    private val bgP = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xD910151E.toInt() }
    private val brP = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0x4838BDF8; style = Paint.Style.STROKE; strokeWidth = dp }
    private val txtP = Paint(Paint.ANTI_ALIAS_FLAG).apply { typeface = Typeface.MONOSPACE }
    private val gridP = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0x3794A3B8; strokeWidth = dp; pathEffect = DashPathEffect(floatArrayOf(3 * dp, 3 * dp), 0f) }
    private val barP = Paint(Paint.ANTI_ALIAS_FLAG)
    private val rect = RectF()
    fun setChartData(t: String, items: List<ModeMetric>) { title = t; data = items; invalidate() }
    override fun onDraw(canvas: Canvas) {
        rect.set(dp, dp, width - dp, height - dp); canvas.drawRoundRect(rect, 8 * dp, 8 * dp, bgP); canvas.drawRoundRect(rect, 8 * dp, 8 * dp, brP)
        val l = 12 * dp; val r = width - 12 * dp
        txtP.apply { color = 0xFF38BDF8.toInt(); textSize = 11 * dp; textAlign = Paint.Align.LEFT; isFakeBoldText = true }
        canvas.drawText(title, l, 20 * dp, txtP)
        if (data.isEmpty()) { txtP.apply { color = 0xFF64748B.toInt(); textAlign = Paint.Align.CENTER; isFakeBoldText = false }; canvas.drawText("Sin datos todavía", width * 0.5f, height * 0.56f, txtP); return }
        drawGroup(canvas, 38 * dp, l, r, "SPEEDUP VS SECUENCIAL (x)", true)
        drawGroup(canvas, 148 * dp, l, r, "TIEMPO PROMEDIO (ms)", false)
    }
    private fun drawGroup(canvas: Canvas, y0: Float, l: Float, r: Float, head: String, sp: Boolean) {
        txtP.apply { color = 0xFF94A3B8.toInt(); textSize = 9.5f * dp; textAlign = Paint.Align.LEFT; isFakeBoldText = true }
        canvas.drawText(head, l, y0, txtP)
        val bL = l + 90 * dp; val bR = r - 66 * dp; val bW = (bR - bL).coerceAtLeast(20 * dp); val top0 = y0 + 6 * dp; val rowH = 21 * dp
        for (q in 1..4) canvas.drawLine(bL + bW * q / 4f, top0, bL + bW * q / 4f, top0 + data.size * rowH - 4 * dp, gridP)
        val maxV = (if (sp) data.maxOf { it.speedup } else data.maxOf { it.ms }).coerceAtLeast(0.01)
        data.forEachIndexed { idx, m ->
            val t = top0 + idx * rowH + 3 * dp; val b = t + 11 * dp
            txtP.apply { color = 0xFFF1F5F9.toInt(); textSize = 10 * dp; textAlign = Paint.Align.LEFT; isFakeBoldText = false }; canvas.drawText(m.label, l, b - 1 * dp, txtP)
            barP.shader = null; barP.color = 0xFF141C28.toInt(); rect.set(bL, t, bR, b); canvas.drawRoundRect(rect, 3 * dp, 3 * dp, barP)
            val v = if (sp) m.speedup else m.ms; val x2 = bL + bW * (v / maxV).toFloat().coerceIn(0.03f, 1f)
            barP.shader = LinearGradient(bL, 0f, x2, 0f, if (m.accent) 0xFF0E7490.toInt() else 0xFF334155.toInt(), if (m.accent) 0xFF38BDF8.toInt() else 0xFF64748B.toInt(), Shader.TileMode.CLAMP)
            rect.set(bL, t, x2, b); canvas.drawRoundRect(rect, 3 * dp, 3 * dp, barP)
            txtP.apply { color = if (m.accent) 0xFF38BDF8.toInt() else 0xFFCBD5E1.toInt(); textAlign = Paint.Align.RIGHT; isFakeBoldText = true }
            canvas.drawText(if (sp) String.format(Locale.US, "%.2fx", v) else String.format(Locale.US, "%.2f ms", v), r, b - 1 * dp, txtP)
        }
    }
}

// ============================================================================
// ACTIVIDAD PRINCIPAL
// ============================================================================

class MainActivity : AppCompatActivity() {

    companion object {
        init { System.loadLibrary("chromakey") }
        @JvmStatic external fun nativeGetSimdBackend(): String
        @JvmStatic external fun nativeGetCpuCoreCount(): Int
        @JvmStatic external fun nativeAcquireCameraFrame(src: ByteBuffer, sw: Int, sh: Int, stride: Int, rot: Int, mirror: Boolean, dst: Bitmap): Double
        @JvmStatic external fun nativePrepareBackground(srcOrNull: Bitmap?, dst: Bitmap, presetId: Int)
        @JvmStatic external fun nativeGenerateDemoFrame(fg: Bitmap, kr: Int, kg: Int, kb: Int, frameIdx: Int): Double
        @JvmStatic external fun nativeSampleColorC0(orig: Bitmap, cx: Int, cy: Int): Int
        @JvmStatic external fun nativeProcessChromaKey(fg: Bitmap, bg: Bitmap, out: Bitmap, mask: Bitmap, r0: Int, g0: Int, b0: Int, t: Int, t1: Int, t2: Int, algo: Int, simd: Boolean, mt: Boolean, hilos: Int, outMs: DoubleArray): Boolean
        @JvmStatic external fun nativeRunBenchmarkSuite(fg: Bitmap?, bg: Bitmap?, r0: Int, g0: Int, b0: Int, t: Int, t1: Int, t2: Int, algo: Int, ambos: Boolean): Array<String>
    }

    private data class ChartPoint(val w: Int, val h: Int, val algo: String, val mode: String, val threads: Int, val ms: Double, val speedup: Double)
    private lateinit var binding: ActivityMainBinding
    private val procExec = Executors.newSingleThreadExecutor()
    private val benchExec = Executors.newSingleThreadExecutor()
    private val lock = Any()
    private val dp by lazy { resources.displayMetrics.density }

    @Volatile private var keyR = 0; @Volatile private var keyG = 177; @Volatile private var keyB = 64
    @Volatile private var thBin = 85; @Volatile private var th1 = 60; @Volatile private var th2 = 120
    @Volatile private var algoId = 0; @Volatile private var useSimd = true; @Volatile private var useMt = true; @Volatile private var nThreads = 4
    @Volatile private var targetLong = 1280; @Volatile private var targetShort = 720; @Volatile private var actW = 720; @Volatile private var actH = 1280
    @Volatile private var lensFacing = CameraSelector.LENS_FACING_BACK; @Volatile private var frozen = false; @Volatile private var demoMode = false; @Volatile private var hasFrame = false
    @Volatile private var viewIdx = 0 // 0=Proc, 1=Orig, 2=Mask, 3=Triple

    private var workOrig: Bitmap? = null; private var workBg: Bitmap? = null; private var workOut: Bitmap? = null; private var workMask: Bitmap? = null
    private var dispOrig: Bitmap? = null; private var dispOut: Bitmap? = null; private var dispMask: Bitmap? = null; private var rawBg: Bitmap? = null
    private var bgPreset = 0; private var camProvider: ProcessCameraProvider? = null
    private var backend = "NEON"; private var cores = 4; private var lastNs = 0L; private var fpsAvg = 0.0; private var demoIdx = 0
    @Volatile private var lastAcq = 0.0; @Volatile private var lastAlgo = 0.0; @Volatile private var lastViz = 0.0; @Volatile private var lastTot = 0.0; @Volatile private var lastFps = 0.0
    private val outMs = DoubleArray(1); private var demoLoop = false; private val demoHandler by lazy { Handler(mainLooper) }
    private var csvReport = ""; private var mdReport = ""; private var chartPts: List<ChartPoint> = emptyList()
    private var chartW = 1920; private var chartAlgo = "Binario"
    private lateinit var threadBtns: List<AppCompatButton>

    private val camPerm = registerForActivityResult(ActivityResultContracts.RequestPermission()) { ok ->
        if (ok) { demoMode = false; updateSourceUi(); startCamera() } else { toast("Sin permiso cámara -> Modo Demo"); enableDemo() }
    }
    private val bgPicker = registerForActivityResult(ActivityResultContracts.GetContent()) { uri -> if (uri != null) loadBg(uri) }
    private val storPerm = registerForActivityResult(ActivityResultContracts.RequestPermission()) { ok -> if (ok) saveTriplet() else toast("Permiso requerido") }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        backend = nativeGetSimdBackend(); cores = nativeGetCpuCoreCount().coerceAtLeast(1)
        val threadOpts = listOf(1, 2, 4, 6, 8)
        nThreads = threadOpts.minByOrNull { kotlin.math.abs(it - cores.coerceIn(1, 8)) } ?: 4

        applyOpticalStyling()
        buildControls(threadOpts)
        ensureBuffers(actW, actH)
        updateModeHud(); updateColorBadge(); updateSourceUi()

        onBackPressedDispatcher.addCallback(this, object : OnBackPressedCallback(true) {
            override fun handleOnBackPressed() {
                if (binding.benchmarkOverlay.visibility == View.VISIBLE) binding.benchmarkOverlay.visibility = View.GONE
                else { isEnabled = false; onBackPressedDispatcher.onBackPressed() }
            }
        })
        if (ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED) startCamera()
        else camPerm.launch(Manifest.permission.CAMERA)
    }

    override fun onDestroy() {
        super.onDestroy(); demoLoop = false; demoHandler.removeCallbacksAndMessages(null)
        camProvider?.unbindAll(); procExec.shutdown(); benchExec.shutdown()
    }

    // ---- Estilo visual oscuro #07090D / #10151E / #38BDF8 sin múltiples XML ----
    private fun boxBg(col: Int, strokeCol: Int, rDp: Float, strokeDp: Float = 1f) = GradientDrawable().apply {
        setColor(col); setStroke((strokeDp * dp).toInt(), strokeCol); cornerRadius = rDp * dp
    }
    private fun btnBg() = StateListDrawable().apply {
        addState(intArrayOf(-android.R.attr.state_enabled), boxBg(0x990B0F16.toInt(), 0x26475569, 8f))
        addState(intArrayOf(android.R.attr.state_pressed), GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, intArrayOf(0xFF264E6B.toInt(), 0xFF11273A.toInt())).apply { setStroke((1.5f * dp).toInt(), 0xFF38BDF8.toInt()); cornerRadius = 8 * dp })
        addState(intArrayOf(android.R.attr.state_selected), GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, intArrayOf(0xFF1C3D57.toInt(), 0xFF0D2030.toInt())).apply { setStroke((1.5f * dp).toInt(), 0xFF38BDF8.toInt()); cornerRadius = 8 * dp })
        addState(intArrayOf(), GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, intArrayOf(0xFF1A2332.toInt(), 0xFF0B0F17.toInt())).apply { setStroke(dp.toInt(), 0x6638BDF8); cornerRadius = 8 * dp })
    }
    private fun shutterLayer(outer: Int, innerTop: Int, innerBot: Int, strokeIn: Int) = LayerDrawable(arrayOf(
        GradientDrawable().apply { shape = GradientDrawable.OVAL; setColor(0x1A38BDF8); setStroke((2 * dp).toInt(), outer) },
        GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, intArrayOf(innerTop, innerBot)).apply { shape = GradientDrawable.OVAL; setStroke((1.5f * dp).toInt(), strokeIn) }
    )).apply { val p = (5 * dp).toInt(); setLayerInset(1, p, p, p, p) }

    private fun applyOpticalStyling() {
        val hudBg = boxBg(0xD910151E.toInt(), 0x4538BDF8, 8f)
        val panelBg = boxBg(0xD910151E.toInt(), 0x3838BDF8, 10f)
        listOf(binding.hudOverlay, binding.hudColorBadge, binding.hudSourceBadge, binding.tagOrig, binding.tagMask, binding.tagProc).forEach { it.background = hudBg }
        listOf(binding.tabControlPanel, binding.benchPanelInfo, binding.benchPanelCtrl, binding.benchPanelTable).forEach { it.background = panelBg }
        binding.hudDot.background = GradientDrawable().apply { shape = GradientDrawable.OVAL; setColor(0xFF38BDF8.toInt()) }
        listOf(binding.btnPresetGreen, binding.btnPresetBlue, binding.btnPickBackground, binding.btnOpenBenchmark, binding.btnBenchBack, binding.btnRunSuite, binding.btnExportFiles, binding.btnCopyReport).forEach { it.background = btnBg() }
        binding.btnSaveImages.background = StateListDrawable().apply {
            addState(intArrayOf(android.R.attr.state_pressed), shutterLayer(0xFF7DD3FC.toInt(), 0xFF296387.toInt(), 0xFF123247.toInt(), 0xFF38BDF8.toInt()))
            addState(intArrayOf(), shutterLayer(0xFF38BDF8.toInt(), 0xFF1A364C.toInt(), 0xFF0A141E.toInt(), 0xFF7DD3FC.toInt()))
        }
        val states = arrayOf(intArrayOf(android.R.attr.state_checked), intArrayOf())
        binding.switchSimd.thumbTintList = ColorStateList(states, intArrayOf(0xFF38BDF8.toInt(), 0xFF64748B.toInt()))
        binding.switchSimd.trackTintList = ColorStateList(states, intArrayOf(0x5938BDF8, 0xFF243040.toInt()))
        binding.switchMultithreading.thumbTintList = binding.switchSimd.thumbTintList
        binding.switchMultithreading.trackTintList = binding.switchSimd.trackTintList
        binding.tvSimdBackendTitle.text = "ISA: $backend • $cores CORES"
        binding.switchSimd.text = if (backend.contains("NEON")) "SIMD NEON" else "SIMD SSE4.1"
    }

    private fun populateChips(row: LinearLayout, labels: List<String>, initIdx: Int, textSp: Float = 10.5f, onPick: (Int, AppCompatButton) -> Unit): List<AppCompatButton> {
        row.removeAllViews()
        val btns = labels.mapIndexed { idx, txt ->
            AppCompatButton(this).apply {
                layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 1f).apply { if (idx < labels.lastIndex) marginEnd = (4 * dp).toInt() }
                background = btnBg(); typeface = Typeface.MONOSPACE; isAllCaps = false; text = txt; textSize = textSp; setPadding(0, 0, 0, 0)
                isSelected = (idx == initIdx); setTextColor(if (isSelected) 0xFF38BDF8.toInt() else 0xFF94A3B8.toInt())
                row.addView(this)
            }
        }
        btns.forEachIndexed { idx, b ->
            b.setOnClickListener {
                btns.forEach { it.isSelected = (it == b); it.setTextColor(if (it == b) 0xFF38BDF8.toInt() else 0xFF94A3B8.toInt()) }
                onPick(idx, b)
            }
        }
        return btns
    }

    private fun onSeek(sb: SeekBar, fn: (Int, Boolean) -> Unit) = sb.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
        override fun onProgressChanged(s: SeekBar?, p: Int, u: Boolean) = fn(p, u)
        override fun onStartTrackingTouch(s: SeekBar?) {}
        override fun onStopTrackingTouch(s: SeekBar?) {}
    })

    @SuppressLint("ClickableViewAccessibility")
    private fun buildControls(threadOpts: List<Int>) {
        val contents = listOf(binding.tabContentChroma, binding.tabContentEngine, binding.tabContentCamera)
        val tabViews = listOf("1. Chroma", "2. Motor SIMD/Hilos", "3. Cámara").mapIndexed { idx, title ->
            TextView(this).apply {
                layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, if (idx == 1) 1.25f else 1f)
                text = title; gravity = Gravity.CENTER; typeface = Typeface.MONOSPACE; textSize = 11f; setTypeface(typeface, Typeface.BOLD)
                binding.tabBarRow.addView(this)
            }
        }
        fun selectTab(sel: Int) = tabViews.forEachIndexed { i, tv ->
            val on = i == sel; tv.setTextColor(if (on) 0xFF38BDF8.toInt() else 0xFF94A3B8.toInt())
            tv.setBackgroundColor(if (on) 0x1A38BDF8 else 0); contents[i].visibility = if (on) View.VISIBLE else View.GONE
        }
        tabViews.forEachIndexed { i, tv -> tv.setOnClickListener { selectTab(i) } }
        selectTab(0)

        populateChips(binding.rowViewModes, listOf("Procesada", "Original", "Máscara", "Triple"), 0) { i, _ ->
            viewIdx = i; val tri = (i == 3)
            binding.mainImageView.visibility = if (tri) View.GONE else View.VISIBLE
            binding.tripleContainer.visibility = if (tri) View.VISIBLE else View.GONE
            refreshUiBitmaps()
        }
        populateChips(binding.rowAlgoModes, listOf("Binario (T)", "Gradual"), 0) { i, _ ->
            algoId = i
            binding.binaryThresholdGroup.visibility = if (i == 0) View.VISIBLE else View.GONE
            binding.gradualThresholdGroup.visibility = if (i == 1) View.VISIBLE else View.GONE
            reprocessIfStatic()
        }
        threadBtns = populateChips(binding.rowThreads, threadOpts.map { "$it" }, threadOpts.indexOf(nThreads)) { i, _ ->
            nThreads = threadOpts[i]; updateModeHud(); reprocessIfStatic()
        }
        populateChips(binding.rowResolutions, listOf("640×480", "1280×720", "1920×1080"), 1) { i, _ ->
            val (l, s) = listOf(640 to 480, 1280 to 720, 1920 to 1080)[i]
            targetLong = l; targetShort = s
            ensureBuffers(if (actH > actW) s else l, if (actH > actW) l else s)
            if (!demoMode) startCamera() else reprocessIfStatic()
        }
        populateChips(binding.rowCameraActions, listOf("Cambiar Cám", "Pausa", "Demo", "Fondo Base"), -1, 10f) { i, b ->
            b.isSelected = false; b.setTextColor(0xFFF1F5F9.toInt())
            when (i) {
                0 -> { lensFacing = if (lensFacing == CameraSelector.LENS_FACING_BACK) CameraSelector.LENS_FACING_FRONT else CameraSelector.LENS_FACING_BACK; if (!demoMode) startCamera() }
                1 -> { frozen = !frozen; b.text = if (frozen) "Reanudar" else "Pausa"; updateSourceUi() }
                2 -> { if (demoMode) { demoMode = false; demoLoop = false; camPerm.launch(Manifest.permission.CAMERA) } else enableDemo(); updateSourceUi() }
                3 -> { rawBg = null; bgPreset = (bgPreset + 1) % 3; synchronized(lock) { rebuildBgLocked() }; reprocessIfStatic(); toast("Fondo base #${bgPreset + 1}") }
            }
        }

        onSeek(binding.seekThresholdBinary) { p, u -> thBin = p; binding.tvThresholdBinary.text = String.format(Locale.US, "UMBRAL T = %03d   (T² = %d)", p, p * p); if (u) reprocessIfStatic() }
        onSeek(binding.seekThreshold1) { p, u -> th1 = p.coerceIn(0, 441); if (th2 <= th1) { th2 = th1 + 1; binding.seekThreshold2.progress = th2 }; updateGradualLbl(); if (u) reprocessIfStatic() }
        onSeek(binding.seekThreshold2) { p, u -> th2 = p.coerceIn(1, 442); if (th1 >= th2) { th1 = th2 - 1; binding.seekThreshold1.progress = th1 }; updateGradualLbl(); if (u) reprocessIfStatic() }

        binding.switchSimd.setOnCheckedChangeListener { _, c -> useSimd = c; updateModeHud(); reprocessIfStatic() }
        binding.switchMultithreading.setOnCheckedChangeListener { _, c ->
            useMt = c; binding.tvThreadsLabel.alpha = if (c) 1f else 0.45f
            threadBtns.forEach { it.isEnabled = c; it.alpha = if (c) 1f else 0.45f }
            updateModeHud(); reprocessIfStatic()
        }
        binding.btnPresetGreen.setOnClickListener { setKeyColor(0, 177, 64); binding.reticleView.visibility = View.GONE }
        binding.btnPresetBlue.setOnClickListener { setKeyColor(0, 71, 187); binding.reticleView.visibility = View.GONE }
        binding.btnPickBackground.setOnClickListener { bgPicker.launch("image/*") }
        binding.btnSaveImages.setOnClickListener {
            if (Build.VERSION.SDK_INT <= 28 && ContextCompat.checkSelfPermission(this, Manifest.permission.WRITE_EXTERNAL_STORAGE) != PackageManager.PERMISSION_GRANTED)
                storPerm.launch(Manifest.permission.WRITE_EXTERNAL_STORAGE) else saveTriplet()
        }
        binding.btnOpenBenchmark.setOnClickListener { openBenchmark() }
        binding.btnBenchBack.setOnClickListener { binding.benchmarkOverlay.visibility = View.GONE }
        binding.btnRunSuite.setOnClickListener { runBenchmark() }
        binding.btnExportFiles.setOnClickListener { exportReports() }
        binding.btnCopyReport.setOnClickListener {
            if (mdReport.isEmpty()) return@setOnClickListener
            (getSystemService(CLIPBOARD_SERVICE) as ClipboardManager).setPrimaryClip(ClipData.newPlainText("Benchmark", mdReport))
            toast("Reporte copiado")
        }
        populateChips(binding.rowChartRes, listOf("480p", "720p", "1080p"), 2, 10f) { i, _ -> chartW = listOf(640, 1280, 1920)[i]; refreshChart() }
        populateChips(binding.rowChartAlgo, listOf("Binario", "Gradual"), 0, 10f) { i, _ -> chartAlgo = if (i == 0) "Binario" else "Gradual"; refreshChart() }

        val touch = View.OnTouchListener { v, ev ->
            if ((ev.action == MotionEvent.ACTION_DOWN || ev.action == MotionEvent.ACTION_MOVE) && v is ImageView) pickColor(v, ev)
            true
        }
        listOf(binding.mainImageView, binding.tripleOriginalView, binding.tripleProcessedView).forEach { it.setOnTouchListener(touch) }
    }

    private fun updateGradualLbl() {
        binding.tvThreshold1.text = String.format(Locale.US, "T₁ = %03d  (T₁² = %d)", th1, th1 * th1)
        binding.tvThreshold2.text = String.format(Locale.US, "T₂ = %03d  (T₂² = %d)", th2, th2 * th2)
    }
    private fun updateSourceUi() {
        binding.hudSourceBadge.text = "${if (demoMode) "DEMO" else "CAM"}: ${if (frozen) "PAUSA" else "VIVO"}"
        (binding.rowCameraActions.getChildAt(1) as? TextView)?.text = if (frozen) "Reanudar" else "Pausa"
        (binding.rowCameraActions.getChildAt(2) as? TextView)?.text = if (demoMode) "Cámara" else "Demo"
    }
    private fun updateModeHud() {
        val isa = if (backend.contains("NEON")) "NEON" else "SSE4.1"
        binding.hudModeText.text = when {
            useSimd && useMt -> "HÍBRIDA [$isa + ${nThreads}T]"
            useSimd -> "SIMD [$isa]"
            useMt -> "MULTIHILO [${nThreads}T]"
            else -> "SECUENCIAL [NO-VEC]"
        }
        binding.tvEngineModeSummary.text = "MODO ACTIVO: ${binding.hudModeText.text}"
    }
    private fun updateColorBadge() {
        val c = Color.rgb(keyR, keyG, keyB)
        binding.colorSwatchView.setBackgroundColor(c); binding.reticleView.setTargetColor(c)
        binding.hudColorText.text = String.format(Locale.US, "C₀ RGB(%03d,%03d,%03d) • TOCAR", keyR, keyG, keyB)
    }
    private fun setKeyColor(r: Int, g: Int, b: Int) { keyR = r; keyG = g; keyB = b; updateColorBadge(); reprocessIfStatic() }

    private fun ensureBuffers(w: Int, h: Int) {
        synchronized(lock) {
            if (actW == w && actH == h && workOrig != null) return
            actW = w; actH = h
            fun bmp() = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888)
            workOrig = bmp(); workBg = bmp(); workOut = bmp(); workMask = bmp()
            dispOrig = bmp(); dispOut = bmp(); dispMask = bmp(); rebuildBgLocked()
        }
        runOnUiThread { binding.hudResText.text = "${w}×${h}" }
    }
    private fun rebuildBgLocked() { workBg?.let { nativePrepareBackground(rawBg, it, bgPreset) } }

    private fun loadBg(uri: Uri) = procExec.execute {
        try {
            val o1 = BitmapFactory.Options().apply { inJustDecodeBounds = true }
            contentResolver.openInputStream(uri)?.use { BitmapFactory.decodeStream(it, null, o1) }
            var ss = 1; while (o1.outWidth / ss > 3840 || o1.outHeight / ss > 3840) ss *= 2
            contentResolver.openInputStream(uri)?.use { s ->
                val d = BitmapFactory.decodeStream(s, null, BitmapFactory.Options().apply { inSampleSize = ss; inPreferredConfig = Bitmap.Config.ARGB_8888 }) ?: return@use
                synchronized(lock) { rawBg = if (d.config == Bitmap.Config.ARGB_8888) d else d.copy(Bitmap.Config.ARGB_8888, false); rebuildBgLocked() }
                runOnUiThread { toast("Fondo cargado") }; reprocessIfStatic()
            }
        } catch (e: Exception) { runOnUiThread { toast("Error fondo: ${e.message}") } }
    }

    private fun startCamera() {
        val fut = ProcessCameraProvider.getInstance(this)
        fut.addListener({
            try {
                val p = fut.get(); camProvider = p
                val pref = CameraSelector.Builder().requireLensFacing(lensFacing).build()
                val sel = when {
                    p.hasCamera(pref) -> pref
                    p.hasCamera(CameraSelector.DEFAULT_BACK_CAMERA) -> { lensFacing = CameraSelector.LENS_FACING_BACK; CameraSelector.DEFAULT_BACK_CAMERA }
                    p.hasCamera(CameraSelector.DEFAULT_FRONT_CAMERA) -> { lensFacing = CameraSelector.LENS_FACING_FRONT; CameraSelector.DEFAULT_FRONT_CAMERA }
                    else -> { enableDemo(); return@addListener }
                }
                val res = ResolutionSelector.Builder().setResolutionStrategy(ResolutionStrategy(Size(targetLong, targetShort), ResolutionStrategy.FALLBACK_RULE_CLOSEST_HIGHER_THEN_LOWER)).build()
                val ana = ImageAnalysis.Builder().setOutputImageFormat(ImageAnalysis.OUTPUT_IMAGE_FORMAT_RGBA_8888)
                    .setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST).setResolutionSelector(res).build()
                ana.setAnalyzer(procExec) { handleFrame(it) }
                p.unbindAll(); p.bindToLifecycle(this, sel, ana)
            } catch (_: Exception) { enableDemo() }
        }, ContextCompat.getMainExecutor(this))
    }

    private fun enableDemo() {
        demoMode = true; camProvider?.unbindAll(); updateSourceUi(); demoLoop = true
        demoHandler.post(object : Runnable {
            override fun run() {
                if (!demoLoop || !demoMode) return
                if (!frozen) procExec.execute { processDemo() }
                demoHandler.postDelayed(this, 33L)
            }
        })
    }

    private fun handleFrame(img: ImageProxy) {
        try {
            if (frozen || demoMode) return
            val rot = img.imageInfo.rotationDegrees; val swap = (rot == 90 || rot == 270)
            val port = if (swap) img.width > img.height else img.height > img.width
            ensureBuffers(if (port) targetShort else targetLong, if (port) targetLong else targetShort)
            val acq: Double; var ok = false
            synchronized(lock) {
                val pl = img.planes[0]
                acq = nativeAcquireCameraFrame(pl.buffer, img.width, img.height, pl.rowStride, rot, lensFacing == CameraSelector.LENS_FACING_FRONT, workOrig ?: return)
                if (acq >= 0.0) { ok = runNativeChromaLocked(); if (ok) swapLocked() }
            }
            if (ok) publishFrame(acq, outMs[0])
        } finally { img.close() }
    }

    private fun processDemo() {
        ensureBuffers(if (actH > actW) targetShort else targetLong, if (actH > actW) targetLong else targetShort)
        val acq: Double; val ok: Boolean
        synchronized(lock) {
            acq = nativeGenerateDemoFrame(workOrig ?: return, 0, 177, 64, demoIdx++)
            ok = runNativeChromaLocked(); if (ok) swapLocked()
        }
        if (ok) publishFrame(acq, outMs[0])
    }

    private fun reprocessIfStatic() {
        if (!frozen && !demoMode) return
        procExec.execute {
            val ok: Boolean
            synchronized(lock) {
                val src = dispOrig ?: return@execute; val dst = workOrig ?: return@execute
                Canvas(dst).drawBitmap(src, 0f, 0f, null)
                ok = runNativeChromaLocked(); if (ok) swapLocked()
            }
            if (ok) publishFrame(0.0, outMs[0])
        }
    }

    private fun runNativeChromaLocked() = nativeProcessChromaKey(
        workOrig!!, workBg!!, workOut!!, workMask!!, keyR, keyG, keyB, thBin, th1, th2, algoId, useSimd, useMt, nThreads, outMs
    )
    private fun swapLocked() {
        dispOrig = workOrig.also { workOrig = dispOrig }
        dispOut = workOut.also { workOut = dispOut }
        dispMask = workMask.also { workMask = dispMask }
        hasFrame = true
    }

    private fun publishFrame(acq: Double, algo: Double) {
        val now = System.nanoTime()
        if (lastNs > 0L) { val d = (now - lastNs) / 1e6; if (d > 0.5) fpsAvg = if (fpsAvg <= 0) 1000 / d else fpsAvg * 0.8 + 200 / d }
        lastNs = now
        runOnUiThread {
            val v0 = System.nanoTime(); refreshUiBitmaps()
            val viz = (System.nanoTime() - v0) / 1e6; val tot = acq + algo + viz
            val aFps = if (algo > 0.001) 1000 / algo else 0.0; val rFps = if (fpsAvg > 0) fpsAvg else if (tot > 0) 1000 / tot else 0.0
            binding.hudTimingText.text = String.format(Locale.US, "ALGO: %.2f ms (%.0f aFPS) | REAL: %.1f FPS", algo, aFps, rFps)
            binding.hudBreakdownText.text = String.format(Locale.US, "ADQ: %.2f ms | ALGO: %.2f ms | VIZ: %.2f ms | TOT: %.2f ms", acq, algo, viz, tot)
            lastAcq = acq; lastAlgo = algo; lastViz = viz; lastTot = tot; lastFps = rFps
        }
    }

    private fun refreshUiBitmaps() {
        val o: Bitmap?; val out: Bitmap?; val m: Bitmap?
        synchronized(lock) { o = dispOrig; out = dispOut; m = dispMask }
        when (viewIdx) {
            0 -> binding.mainImageView.setImageBitmap(out)
            1 -> binding.mainImageView.setImageBitmap(o)
            2 -> binding.mainImageView.setImageBitmap(m)
            else -> { binding.tripleOriginalView.setImageBitmap(o); binding.tripleMaskView.setImageBitmap(m); binding.tripleProcessedView.setImageBitmap(out) }
        }
    }

    private fun pickColor(iv: ImageView, ev: MotionEvent) {
        val inv = Matrix(); if (!iv.imageMatrix.invert(inv)) return
        val pts = floatArrayOf(ev.x, ev.y); inv.mapPoints(pts)
        val c = synchronized(lock) { dispOrig?.let { nativeSampleColorC0(it, pts[0].toInt(), pts[1].toInt()) } ?: -1 }
        if (c < 0) return
        setKeyColor((c shr 16) and 0xFF, (c shr 8) and 0xFF, c and 0xFF)
        val lv = IntArray(2); val lc = IntArray(2); iv.getLocationInWindow(lv); binding.previewContainer.getLocationInWindow(lc)
        val sz = if (binding.reticleView.width > 0) binding.reticleView.width.toFloat() else 48f * dp
        binding.reticleView.x = (lv[0] - lc[0]) + ev.x - sz * 0.5f; binding.reticleView.y = (lv[1] - lc[1]) + ev.y - sz * 0.5f
        binding.reticleView.visibility = View.VISIBLE
    }

    private fun openBenchmark() {
        binding.tvBenchmarkDeviceInfo.text = "Dispositivo: ${Build.MANUFACTURER} ${Build.MODEL} • Backend: $backend ($cores cores)"
        binding.tvPipelineSummary.text = String.format(Locale.US, "En vivo (%dx%d): Adq=%.2f | Algo=%.2f | Viz=%.2f | Tot=%.2f ms (%.1f FPS)", actW, actH, lastAcq, lastAlgo, lastViz, lastTot, lastFps)
        binding.benchmarkOverlay.visibility = View.VISIBLE
    }

    private fun runBenchmark() {
        binding.btnRunSuite.isEnabled = false; binding.progressBenchmark.visibility = View.VISIBLE
        binding.tvBenchmarkTable.text = "Ejecutando pruebas en C++..."
        val ambos = binding.cbBothAlgorithms.isChecked; val useLive = binding.cbUseLiveFrame.isChecked
        var fgS: Bitmap? = null; var bgS: Bitmap? = null
        if (useLive) synchronized(lock) { if (hasFrame) fgS = dispOrig?.copy(Bitmap.Config.ARGB_8888, false); bgS = workBg?.copy(Bitmap.Config.ARGB_8888, false) }
        benchExec.execute {
            val res = nativeRunBenchmarkSuite(fgS, bgS, keyR, keyG, keyB, thBin, th1, th2, algoId, ambos)
            val pts = res[2].lineSequence().filter { it.isNotBlank() }.map { l ->
                val s = l.split(";")
                ChartPoint(s[0].toInt(), s[1].toInt(), s[2], s[3], s[4].toInt(), s[5].toDouble(), s[6].toDouble())
            }.toList()
            runOnUiThread {
                binding.progressBenchmark.visibility = View.GONE; binding.btnRunSuite.isEnabled = true
                binding.btnExportFiles.isEnabled = true; binding.btnCopyReport.isEnabled = true
                binding.tvBenchmarkTable.text = res[0]; csvReport = res[1]; chartPts = pts
                mdReport = "# Benchmark ChromaKey Lab 12\n\n${binding.tvBenchmarkDeviceInfo.text}\n${binding.tvPipelineSummary.text}\n\n```text\n${res[0]}\n```\n"
                if (chartPts.none { it.algo == chartAlgo }) {
                    chartAlgo = chartPts.firstOrNull()?.algo ?: "Binario"
                    val ai = if (chartAlgo == "Gradual") 1 else 0
                    for (k in 0 until binding.rowChartAlgo.childCount) (binding.rowChartAlgo.getChildAt(k) as? AppCompatButton)?.apply {
                        isSelected = (k == ai); setTextColor(if (isSelected) 0xFF38BDF8.toInt() else 0xFF94A3B8.toInt())
                    }
                }
                refreshChart()
            }
        }
    }

    private fun refreshChart() {
        val sub = chartPts.filter { it.w == chartW && it.algo == chartAlgo }
        if (sub.isEmpty()) { binding.benchmarkChartView.setChartData("Sin datos para ${chartW}p • $chartAlgo", emptyList()); return }
        val bars = listOfNotNull(
            sub.firstOrNull { it.mode == "Secuencial" }?.let { BenchmarkChartView.ModeMetric("Secuencial", it.ms, it.speedup, false) },
            sub.firstOrNull { it.mode == "SIMD" }?.let { BenchmarkChartView.ModeMetric("SIMD (1h)", it.ms, it.speedup, true) },
            sub.filter { it.mode == "Multithreading" }.minByOrNull { it.ms }?.let { BenchmarkChartView.ModeMetric("Multih.(${it.threads}h)", it.ms, it.speedup, false) },
            sub.filter { it.mode == "Hibrida" }.minByOrNull { it.ms }?.let { BenchmarkChartView.ModeMetric("Híbrida(${it.threads}h)", it.ms, it.speedup, true) }
        )
        binding.benchmarkChartView.setChartData("${chartW}×${sub.first().h} • ${chartAlgo.uppercase(Locale.US)}", bars)
    }

    private fun saveTriplet() {
        val imgs = synchronized(lock) {
            if (!hasFrame || dispOrig == null || dispMask == null || dispOut == null) return toast("Sin cuadro")
            listOf("1_original.png" to dispOrig!!.copy(Bitmap.Config.ARGB_8888, false),
                   "2_mascara.png" to dispMask!!.copy(Bitmap.Config.ARGB_8888, false),
                   "3_procesada.png" to dispOut!!.copy(Bitmap.Config.ARGB_8888, false))
        }
        procExec.execute {
            val ts = SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(Date())
            try {
                imgs.forEach { (suf, bmp) -> saveOutput(true, "chromakey_${ts}_$suf", "image/png") { bmp.compress(Bitmap.CompressFormat.PNG, 100, it) } }
                runOnUiThread { toast("3 PNG guardadas en Pictures/ChromaKeyLab12") }
            } catch (e: Exception) { runOnUiThread { toast("Error guardar: ${e.message}") } }
        }
    }

    private fun exportReports() = benchExec.execute {
        val ts = SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(Date())
        try {
            val p1 = saveOutput(false, "chromakey_bench_$ts.csv", "text/csv") { it.write(csvReport.toByteArray()) }
            val p2 = saveOutput(false, "chromakey_bench_$ts.md", "text/markdown") { it.write(mdReport.toByteArray()) }
            runOnUiThread { toast("Exportado:\n$p1\n$p2") }
        } catch (e: Exception) { runOnUiThread { toast("Error exportar: ${e.message}") } }
    }

    private fun saveOutput(isImg: Boolean, name: String, mime: String, writeFn: (OutputStream) -> Unit): String {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            val uriBase = if (isImg) MediaStore.Images.Media.EXTERNAL_CONTENT_URI else MediaStore.Downloads.EXTERNAL_CONTENT_URI
            val dir = "${if (isImg) Environment.DIRECTORY_PICTURES else Environment.DIRECTORY_DOWNLOADS}/ChromaKeyLab12"
            val cv = ContentValues().apply { put(MediaStore.MediaColumns.DISPLAY_NAME, name); put(MediaStore.MediaColumns.MIME_TYPE, mime); put(MediaStore.MediaColumns.RELATIVE_PATH, dir); put(MediaStore.MediaColumns.IS_PENDING, 1) }
            val uri = contentResolver.insert(uriBase, cv) ?: throw IllegalStateException(name)
            contentResolver.openOutputStream(uri)?.use(writeFn)
            cv.clear(); cv.put(MediaStore.MediaColumns.IS_PENDING, 0); contentResolver.update(uri, cv, null, null)
            return "$dir/$name"
        } else {
            @Suppress("DEPRECATION")
            val dir = File(if (isImg) Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_PICTURES) else getExternalFilesDir(Environment.DIRECTORY_DOCUMENTS), "ChromaKeyLab12").apply { mkdirs() }
            return File(dir, name).also { FileOutputStream(it).use(writeFn) }.absolutePath
        }
    }

    private fun toast(msg: String) = Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
}
