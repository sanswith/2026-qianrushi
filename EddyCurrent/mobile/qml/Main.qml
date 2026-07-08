import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

ApplicationWindow {
    id: window

    width: 1280
    height: 800
    visible: true
    title: "drawLine Mobile"

    Material.theme: backend.darkTheme ? Material.Dark : Material.Light
    Material.accent: Material.Teal
    property int inspectionFrameIndex: -1
    property real displayViewportZoomFactor: 1.0
    property int displayViewportStartIndex: 0
    property bool displayViewportFollowLatest: true
    property bool displayViewportGestureActive: false
    property real displayViewportGestureStartZoomFactor: 1.0
    property string displayAnomalySensitivityMode: "balanced"
    property bool displayAlertFocusPinned: false
    property var pinnedAlertFocus: null
    property var focusChannelVisibilitySnapshot: []

    function activeWaveformPoints() {
        return backend.displayShowingImported
            ? backend.playbackWindowPoints
            : backend.livePreviewWindowPoints
    }

    function activeChannelCount() {
        return backend.displayShowingImported
            ? backend.playbackWindowChannelCount
            : backend.livePreviewChannelCount
    }

    function activeChannelLabels() {
        return backend.displayShowingImported
            ? backend.playbackChannelLabels
            : backend.livePreviewChannelLabels
    }

    function activeChannelEntry(index) {
        var entries = backend.displayChannelEntries
        if (!entries || index < 0 || index >= entries.length)
            return null

        return entries[index]
    }

    function visibleChannelEntries() {
        var entries = backend.displayChannelEntries
        if (!entries || entries.length === 0)
            return []

        var visibleEntries = []
        for (var i = 0; i < entries.length; ++i) {
            if (!!entries[i].visible)
                visibleEntries.push(entries[i])
        }
        return visibleEntries
    }

    function isChannelVisible(index) {
        var entry = activeChannelEntry(index)
        return entry ? !!entry.visible : false
    }

    function channelColor(index) {
        var entry = activeChannelEntry(index)
        return entry && entry.color ? entry.color : (backend.darkTheme ? "#94a3b8" : "#64748b")
    }

    function channelLabel(index) {
        var entry = activeChannelEntry(index)
        if (entry && entry.label)
            return entry.label

        var labels = activeChannelLabels()
        return labels[index] || ("CH " + (index + 1))
    }

    function activeVisibleChannelCount() {
        return visibleChannelEntries().length
    }

    function activeCurrentFrameValues() {
        var values = backend.displayShowingImported
            ? backend.playbackCurrentFrameValues
            : backend.livePreviewCurrentFrameValues
        return values ? values : []
    }

    function activeHeatmapFrameCount() {
        return backend.displayShowingImported
            ? backend.playbackHeatmapFrameCount
            : backend.liveHeatmapFrameCount
    }

    function activeHeatmapChannelCount() {
        return backend.displayShowingImported
            ? backend.playbackHeatmapChannelCount
            : backend.liveHeatmapChannelCount
    }

    function activeHeatmapValueMin() {
        return backend.displayShowingImported
            ? backend.playbackHeatmapValueMin
            : backend.liveHeatmapValueMin
    }

    function activeHeatmapValueMax() {
        return backend.displayShowingImported
            ? backend.playbackHeatmapValueMax
            : backend.liveHeatmapValueMax
    }

    function activeHeatmapCellValues() {
        return backend.displayShowingImported
            ? backend.playbackHeatmapCellValues
            : backend.liveHeatmapCellValues
    }

    function activeWindowFrameCount() {
        return backend.displayShowingImported
            ? backend.playbackWindowFrameCount
            : backend.livePreviewWindowFrameCount
    }

    function activeAvailableFrameCount() {
        var points = activeWaveformPoints()
        if (points)
            return points.length

        return activeHeatmapFrameCount()
    }

    function activeViewportRange() {
        var totalCount = activeAvailableFrameCount()
        var zoomFactor = Math.max(1.0, displayViewportZoomFactor)
        if (totalCount <= 0) {
            return {
                totalCount: 0,
                visibleCount: 0,
                startIndex: 0,
                endExclusive: 0,
                maxStart: 0
            }
        }

        var visibleCount = Math.max(1, Math.min(totalCount, Math.round(totalCount / zoomFactor)))
        var maxStart = Math.max(0, totalCount - visibleCount)
        var startIndex = displayViewportFollowLatest
            ? maxStart
            : Math.max(0, Math.min(displayViewportStartIndex, maxStart))

        return {
            totalCount: totalCount,
            visibleCount: visibleCount,
            startIndex: startIndex,
            endExclusive: startIndex + visibleCount,
            maxStart: maxStart
        }
    }

    function syncDisplayViewport() {
        var totalCount = activeAvailableFrameCount()
        var zoomFactor = Math.max(1.0, displayViewportZoomFactor)
        if (Math.abs(displayViewportZoomFactor - zoomFactor) > 0.0001)
            displayViewportZoomFactor = zoomFactor

        var visibleCount = totalCount > 0
            ? Math.max(1, Math.min(totalCount, Math.round(totalCount / zoomFactor)))
            : 0
        var maxStart = Math.max(0, totalCount - visibleCount)
        var nextStart = displayViewportFollowLatest
            ? maxStart
            : Math.max(0, Math.min(displayViewportStartIndex, maxStart))

        if (displayViewportStartIndex !== nextStart)
            displayViewportStartIndex = nextStart
    }

    function setDisplayViewportZoomFactor(factor) {
        var nextFactor = Math.max(1.0, factor)
        if (Math.abs(displayViewportZoomFactor - nextFactor) < 0.0001)
            return

        var rangeBefore = activeViewportRange()
        var relativeStart = rangeBefore.maxStart > 0
            ? rangeBefore.startIndex / rangeBefore.maxStart
            : 1.0

        displayViewportZoomFactor = nextFactor

        var totalCount = activeAvailableFrameCount()
        var visibleCount = totalCount > 0
            ? Math.max(1, Math.min(totalCount, Math.round(totalCount / nextFactor)))
            : 0
        var maxStart = Math.max(0, totalCount - visibleCount)

        if (displayViewportFollowLatest) {
            displayViewportStartIndex = maxStart
            return
        }

        displayViewportStartIndex = Math.round(relativeStart * maxStart)
        syncDisplayViewport()
    }

    function setDisplayViewportZoomFactorAroundPoint(factor, normalizedAnchor) {
        var rangeBefore = activeViewportRange()
        if (rangeBefore.totalCount <= 0)
            return

        var anchor = Math.max(0, Math.min(1, normalizedAnchor))
        var nextFactor = Math.max(1.0, factor)
        var nextVisibleCount = Math.max(1, Math.min(rangeBefore.totalCount, Math.round(rangeBefore.totalCount / nextFactor)))
        var anchorFrame = rangeBefore.startIndex + anchor * Math.max(0, rangeBefore.visibleCount - 1)
        var maxStart = Math.max(0, rangeBefore.totalCount - nextVisibleCount)
        var nextStart = Math.round(anchorFrame - anchor * Math.max(0, nextVisibleCount - 1))
        nextStart = Math.max(0, Math.min(maxStart, nextStart))

        displayViewportFollowLatest = nextStart >= maxStart
        displayViewportStartIndex = nextStart
        setDisplayViewportZoomFactor(nextFactor)
    }

    function panDisplayViewportByFraction(deltaFraction) {
        var range = activeViewportRange()
        if (range.totalCount <= 0 || range.maxStart <= 0)
            return

        var shift = Math.round(deltaFraction * range.visibleCount)
        if (shift === 0)
            return

        var nextStart = Math.max(0, Math.min(range.maxStart, range.startIndex + shift))
        displayViewportStartIndex = nextStart
        displayViewportFollowLatest = nextStart >= range.maxStart
    }

    function panDisplayViewportByPixels(deltaPixels, plotWidth) {
        var usableWidth = Math.max(1, plotWidth)
        panDisplayViewportByFraction(deltaPixels / usableWidth)
    }

    function beginDisplayViewportGesture() {
        displayViewportGestureActive = true
        displayViewportGestureStartZoomFactor = displayViewportZoomFactor
    }

    function endDisplayViewportGesture() {
        displayViewportGestureActive = false
        displayViewportGestureStartZoomFactor = displayViewportZoomFactor
    }

    function handleViewportPinch(scaleDelta, anchorX, plotLeft, plotWidth) {
        var range = activeViewportRange()
        if (range.totalCount <= 0 || plotWidth <= 0)
            return

        var normalizedAnchor = (anchorX - plotLeft) / Math.max(1, plotWidth)
        normalizedAnchor = Math.max(0, Math.min(1, normalizedAnchor))
        var baseFactor = displayViewportGestureActive
            ? displayViewportGestureStartZoomFactor
            : displayViewportZoomFactor
        var nextFactor = Math.max(1.0, Math.min(16.0, baseFactor * scaleDelta))
        setDisplayViewportZoomFactorAroundPoint(nextFactor, normalizedAnchor)
    }

    function handleViewportPan(deltaPixels, plotWidth) {
        if (Math.abs(deltaPixels) < 0.5)
            return

        panDisplayViewportByPixels(-deltaPixels, plotWidth)
    }

    function handleViewportDrag(active, centroidX, translationX, plotLeft, plotWidth) {
        if (!active)
            return

        var range = activeViewportRange()
        if (displayViewportZoomFactor > 1.01 && range.maxStart > 0) {
            handleViewportPan(translationX, plotWidth)
            return
        }

        setInspectionFromPlotX(centroidX, plotLeft, plotWidth)
    }

    function panDisplayViewport(direction) {
        var range = activeViewportRange()
        if (range.totalCount <= 0 || range.maxStart <= 0)
            return

        var step = Math.max(1, Math.round(range.visibleCount * 0.35))
        var nextStart = Math.max(0, Math.min(range.maxStart, range.startIndex + direction * step))
        displayViewportStartIndex = nextStart
        displayViewportFollowLatest = nextStart >= range.maxStart
    }

    function focusDisplayViewportLatest() {
        displayViewportFollowLatest = true
        syncDisplayViewport()
    }

    function resetDisplayViewport() {
        displayViewportZoomFactor = 1.0
        displayViewportFollowLatest = true
        syncDisplayViewport()
    }

    function activeViewportPoints() {
        var points = activeWaveformPoints()
        if (!points || points.length === 0)
            return []

        var range = activeViewportRange()
        return points.slice(range.startIndex, Math.min(points.length, range.endExclusive))
    }

    function activeViewportHeatmapSlice() {
        var frameCount = activeHeatmapFrameCount()
        var channelCount = activeHeatmapChannelCount()
        var values = activeHeatmapCellValues()
        var range = activeViewportRange()

        if (!values || frameCount <= 0 || channelCount <= 0 || range.totalCount <= 0) {
            return {
                frameCount: 0,
                values: []
            }
        }

        var startIndex = Math.max(0, Math.min(range.startIndex, frameCount))
        var endExclusive = Math.max(startIndex, Math.min(range.endExclusive, frameCount))
        var slicedValues = []
        for (var frameIndex = startIndex; frameIndex < endExclusive; ++frameIndex) {
            var frameBase = frameIndex * channelCount
            for (var channel = 0; channel < channelCount; ++channel) {
                var valueIndex = frameBase + channel
                slicedValues.push(valueIndex < values.length ? Number(values[valueIndex]) : 0)
            }
        }

        return {
            frameCount: endExclusive - startIndex,
            values: slicedValues
        }
    }

    function displayViewportSummary() {
        var range = activeViewportRange()
        if (range.totalCount <= 0)
            return "No viewport frames"

        var points = activeViewportPoints()
        var startPoint = points.length > 0 ? points[0] : null
        var endPoint = points.length > 0 ? points[points.length - 1] : null
        var zoomText = displayViewportZoomFactor <= 1.01
            ? "Full"
            : (displayViewportZoomFactor.toFixed(1) + "x")

        if (startPoint && endPoint) {
            return zoomText + " | F " + Number(startPoint.frameIndex) + " to " + Number(endPoint.frameIndex)
        }

        return zoomText + " | " + range.visibleCount + " of " + range.totalCount + " frames"
    }

    function currentSourceLabel() {
        return backend.displayShowingImported ? "Imported playback" : "Live TCP preview"
    }

    function currentSourcePathLabel() {
        return backend.displayShowingImported
            ? (backend.importedFilePath.length > 0 ? backend.importedFilePath : "No imported file")
            : (backend.transportRunning
                ? backend.transportHost + ":" + backend.transportPort
                : "Live listener stopped")
    }

    function leafLabel(value) {
        var text = value ? value.toString() : ""
        if (text.length === 0)
            return "-"

        while (text.length > 1) {
            var lastChar = text.charAt(text.length - 1)
            if (lastChar !== "/" && lastChar !== "\\")
                break
            text = text.substring(0, text.length - 1)
        }

        var separatorIndex = Math.max(text.lastIndexOf("/"), text.lastIndexOf("\\"))
        if (separatorIndex >= 0 && separatorIndex < text.length - 1)
            return text.substring(separatorIndex + 1)

        return text
    }

    function currentSourceArtifactLabel() {
        if (backend.displayShowingImported)
            return backend.importedFilePath.length > 0 ? leafLabel(backend.importedFilePath) : "No imported file"

        return backend.transportRunning
            ? (backend.transportHost + ":" + backend.transportPort)
            : "Listener stopped"
    }

    function displayRangeSummary() {
        return backend.displayRangeAutomatic
            ? ("Auto " + backend.displayAutoRangeMin.toFixed(2) + " to " + backend.displayAutoRangeMax.toFixed(2))
            : ("Manual " + backend.displayManualRangeMin.toFixed(2) + " to " + backend.displayManualRangeMax.toFixed(2))
    }

    function displayFilterSummary() {
        return backend.importFilterEnabled
            ? ("Pattern | cutoff " + Number(backend.importFilterCutoff).toFixed(0) + " Hz")
            : "Raw | filter off"
    }

    function displayFilterScopeSummary() {
        return (backend.displayShowingLive ? "Live preview" : "Imported preview")
            + " | waveform + C-scan"
    }

    function displayFilterEffectSummary() {
        return backend.displayShowingLive
            ? "Preview only | recording stays raw"
            : "Preview only | imported source unchanged"
    }

    function displayAnomalySensitivityLabel() {
        if (displayAnomalySensitivityMode === "high")
            return "High"
        if (displayAnomalySensitivityMode === "low")
            return "Low"
        return "Balanced"
    }

    function displayAnomalyContextFactors() {
        var factors = []
        factors.push(backend.importFilterEnabled ? "Pattern view" : "Raw view")
        factors.push(backend.displayRangeAutomatic ? "Auto range" : "Manual range")
        factors.push(backend.displayShowingLive ? "Live source" : "Imported source")
        return factors
    }

    function displayAnomalyBasisLabel() {
        return displayAnomalySensitivityLabel() + " | " + displayAnomalyContextFactors().join(" | ")
    }

    function displayChannelSummary() {
        if (activeChannelCount() <= 0)
            return "No channels"

        return activeVisibleChannelCount() + "/" + activeChannelCount() + " visible"
    }

    function displaySessionStatusSummary() {
        if (backend.displayShowingImported)
            return backend.importedFrameCount > 0 ? "Imported ready" : "No imported frames"

        if (!backend.transportRunning)
            return "Listener stopped"
        if (backend.transportHasReceivedData)
            return "Receiving live frames"
        if (backend.transportClientConnected)
            return "Client connected"

        return "Listening for client"
    }

    function compareSummaryEntries() {
        var alertFocus = effectiveAlertFocus()
        return [
            { label: "Source", value: currentSourceLabel() },
            { label: backend.displayShowingImported ? "File" : "Endpoint", value: currentSourceArtifactLabel() },
            { label: "Viewport", value: displayViewportSummary() },
            { label: "Frame", value: displayedFrameSummary() },
            { label: "Range", value: displayRangeSummary() },
            { label: "Filter", value: displayFilterSummary() },
            { label: "Filter scope", value: displayFilterScopeSummary() },
            { label: "Filter effect", value: displayFilterEffectSummary() },
            { label: "Alert basis", value: displayAnomalyBasisLabel() },
            { label: "Alert thresholds", value: anomalyThresholdSummary() },
            { label: "Alert focus", value: effectiveAlertFocusSummary(), color: alertFocus.color },
            { label: "Channels", value: displayChannelSummary() },
            { label: "Session", value: displaySessionStatusSummary() }
        ]
    }

    function inspectionReviewSummaryEntries() {
        var point = activeInspectionPoint()
        if (!point)
            return []

        var entries = [
            { label: "Inspect", value: "F " + Number(point.frameIndex) },
            { label: "Current", value: currentFrameSummary() },
            { label: "Filter", value: displayFilterSummary() },
            { label: "Effect", value: displayFilterEffectSummary() },
            { label: "Focus", value: focusInspectionStateSummary() },
            { label: "Review pin", value: inspectionReviewPinStateSummary() },
            { label: "Review focus", value: inspectionReviewFocusAlignmentSummary() },
            { label: "Threshold", value: alertFocusThresholdDistanceSummary() }
        ]

        var shiftWarning = inspectionShiftWarning()
        if (shiftWarning && shiftWarning.strongest) {
            var stepHint = Math.abs(Number(shiftWarning.strongest.deltaFromCurrent))
            entries.push({
                label: shiftWarning.level !== "normal" ? "Review" : "Shift",
                value: shiftWarning.strongest.label + " "
                    + signedAxisValueLabel(shiftWarning.strongest.deltaFromCurrent, stepHint),
                color: shiftWarning.color
            })
            entries.push({
                label: "Level",
                value: shiftWarning.level !== "normal"
                    ? (shiftWarning.label + " | " + Math.round(shiftWarning.ratio * 100) + "% spread")
                    : "Normal shift",
                color: shiftWarning.color
            })
        }

        return entries
    }

    function activeViewportFrameLabelAt(pointIndex) {
        var points = activeViewportPoints()
        if (points && pointIndex >= 0 && pointIndex < points.length)
            return "F " + Number(points[pointIndex].frameIndex)

        var range = activeViewportRange()
        return "F " + Math.max(0, range.startIndex + pointIndex)
    }

    function currentFrameSummary() {
        return backend.displayShowingImported
            ? (backend.playbackCurrentFrameIndex >= 0
                ? "Frame " + backend.playbackCurrentFrameIndex + " / " + backend.playbackLatestFrameIndex
                : "No imported frame")
            : (backend.transportRunning
                ? (backend.livePreviewLatestFrameIndex >= 0
                    ? "Live frame " + backend.livePreviewLatestFrameIndex
                    : "Waiting for live frames")
                : "Live capture stopped")
    }

    function framePointByFrameIndex(points, frameIndex) {
        if (!points || points.length === 0 || frameIndex < 0)
            return null

        for (var i = 0; i < points.length; ++i) {
            if (Number(points[i].frameIndex) === frameIndex)
                return points[i]
        }

        return null
    }

    function activeFramePointByFrameIndex(frameIndex) {
        return framePointByFrameIndex(activeWaveformPoints(), frameIndex)
    }

    function activeViewportPointByFrameIndex(frameIndex) {
        return framePointByFrameIndex(activeViewportPoints(), frameIndex)
    }

    function activeInspectionPoint() {
        return inspectionFrameIndex >= 0
            ? activeViewportPointByFrameIndex(inspectionFrameIndex)
            : null
    }

    function activeViewportPointIndexByFrameIndex(frameIndex) {
        var points = activeViewportPoints()
        if (!points || points.length === 0 || frameIndex < 0)
            return -1

        for (var i = 0; i < points.length; ++i) {
            if (Number(points[i].frameIndex) === frameIndex)
                return i
        }

        return -1
    }

    function activeInspectionPointIndex() {
        return activeViewportPointIndexByFrameIndex(inspectionFrameIndex)
    }

    function displayedFrameValues() {
        var point = activeInspectionPoint()
        return point ? point.values : activeCurrentFrameValues()
    }

    function displayedFrameSummary() {
        var point = activeInspectionPoint()
        if (!point)
            return currentFrameSummary()

        return "Inspecting frame " + Number(point.frameIndex)
    }

    function currentDisplayedFrameIndex() {
        var point = activeInspectionPoint()
        if (point)
            return Number(point.frameIndex)

        return backend.displayShowingImported
            ? Number(backend.playbackCurrentFrameIndex)
            : Number(backend.livePreviewLatestFrameIndex)
    }

    function displayedFrameHeader() {
        if (activeInspectionPoint()) {
            return backend.displayShowingImported
                ? "Inspected imported frame values"
                : "Inspected live frame values"
        }

        return backend.displayShowingImported
            ? "Current imported frame values"
            : "Current live frame values"
    }

    function inspectionFrameLabel() {
        var point = activeInspectionPoint()
        return point ? ("F " + Number(point.frameIndex)) : ""
    }

    function inspectionGuideColor() {
        return backend.darkTheme ? "#f8fafc" : "#0f172a"
    }

    function inspectionGuideSurfaceColor() {
        return backend.darkTheme ? "rgba(248,250,252,0.10)" : "rgba(15,23,42,0.08)"
    }

    function inspectionGuideLabelSurfaceColor() {
        return backend.darkTheme ? "#f8fafc" : "#0f172a"
    }

    function inspectionGuideLabelTextColor() {
        return backend.darkTheme ? "#020617" : "#f8fafc"
    }

    function waveformInspectionHighlightWidth(plotWidth, pointCount) {
        if (pointCount <= 1)
            return Math.max(12, Math.min(32, plotWidth))

        var step = plotWidth / Math.max(1, pointCount - 1)
        return Math.max(8, Math.min(28, step * 0.9))
    }

    function drawInspectionBand(ctx, plotLeft, top, plotWidth, plotHeight, centerX, highlightWidth) {
        if (!isFinite(Number(centerX)) || plotWidth <= 0 || plotHeight <= 0)
            return

        var bandWidth = Math.max(6, Math.min(plotWidth, Number(highlightWidth)))
        var bandLeft = Math.max(plotLeft, Math.min(plotLeft + plotWidth - bandWidth, centerX - bandWidth / 2))
        ctx.fillStyle = inspectionGuideSurfaceColor()
        ctx.fillRect(bandLeft, top, bandWidth, plotHeight)
    }

    function drawInspectionCursor(ctx, plotLeft, top, plotWidth, plotHeight, centerX, labelText) {
        if (!isFinite(Number(centerX)) || plotWidth <= 0 || plotHeight <= 0)
            return

        if (ctx.save)
            ctx.save()

        ctx.strokeStyle = inspectionGuideColor()
        ctx.lineWidth = 1.5
        ctx.beginPath()
        ctx.moveTo(centerX, top)
        ctx.lineTo(centerX, top + plotHeight)
        ctx.stroke()

        if (labelText && labelText.length > 0) {
            var boxWidth = Math.max(34, labelText.length * 7 + 12)
            var boxHeight = 18
            var boxX = Math.max(plotLeft, Math.min(plotLeft + plotWidth - boxWidth, centerX - boxWidth / 2))
            var boxY = top + 4

            ctx.fillStyle = inspectionGuideLabelSurfaceColor()
            ctx.fillRect(boxX, boxY, boxWidth, boxHeight)
            ctx.fillStyle = inspectionGuideLabelTextColor()
            ctx.font = "bold 11px sans-serif"
            ctx.textAlign = "center"
            if (ctx.textBaseline !== undefined)
                ctx.textBaseline = "middle"
            ctx.fillText(labelText, boxX + boxWidth / 2, boxY + boxHeight / 2 + 0.5)
        }

        if (ctx.restore)
            ctx.restore()
    }

    function drawWaveformInspectionSamples(ctx, points, minValue, maxValue, plotLeft, top, plotWidth, plotHeight, inspectedIndex) {
        if (!points || inspectedIndex < 0 || inspectedIndex >= points.length || plotWidth <= 0 || plotHeight <= 0)
            return

        var point = points[inspectedIndex]
        var values = point && point.values ? point.values : null
        var visibleEntries = visibleChannelEntries()
        var shiftWarning = inspectionShiftWarning()
        var strongestShiftIndex = shiftWarning && shiftWarning.strongest
            ? Number(shiftWarning.strongest.index)
            : -1
        if (!values || !visibleEntries || visibleEntries.length === 0)
            return

        var sampleX = plotLeft + (points.length === 1 ? 0.5 : inspectedIndex / Math.max(1, points.length - 1)) * plotWidth
        var valueSpan = Math.max(0.0001, maxValue - minValue)
        var outlineRadius = 5.4
        var fillRadius = 3.7

        if (ctx.save)
            ctx.save()

        for (var i = 0; i < visibleEntries.length; ++i) {
            var channelIndex = Number(visibleEntries[i].index)
            if (channelIndex >= values.length)
                continue

            var sampleValue = Number(values[channelIndex])
            if (!isFinite(sampleValue))
                continue

            var sampleY = top + plotHeight - ((sampleValue - minValue) / valueSpan) * plotHeight
            var isStrongestShift = channelIndex === strongestShiftIndex
            ctx.fillStyle = isStrongestShift && shiftWarning
                ? shiftWarning.color
                : inspectionGuideColor()
            ctx.beginPath()
            ctx.arc(sampleX, sampleY, isStrongestShift ? outlineRadius + 1.1 : outlineRadius, 0, Math.PI * 2)
            ctx.fill()

            ctx.fillStyle = visibleEntries[i].color || channelColor(channelIndex)
            ctx.beginPath()
            ctx.arc(sampleX, sampleY, isStrongestShift ? fillRadius + 0.6 : fillRadius, 0, Math.PI * 2)
            ctx.fill()
        }

        if (ctx.restore)
            ctx.restore()
    }

    function drawHeatmapInspectionCells(ctx, plotLeft, top, cellWidth, cellHeight, visibleChannelCount, inspectedIndex) {
        if (inspectedIndex < 0 || visibleChannelCount <= 0 || cellWidth <= 0 || cellHeight <= 0)
            return

        var cellX = plotLeft + inspectedIndex * cellWidth
        var strokeWidth = Math.max(1.2, Math.min(2.0, Math.min(cellWidth, cellHeight) * 0.14))
        var shiftWarning = inspectionShiftWarning()
        var strongestShiftIndex = shiftWarning && shiftWarning.strongest
            ? Number(shiftWarning.strongest.index)
            : -1
        var visibleEntries = visibleChannelEntries()

        if (ctx.save)
            ctx.save()

        for (var visibleIndex = 0; visibleIndex < visibleChannelCount; ++visibleIndex) {
            var cellY = top + visibleIndex * cellHeight
            var channelIndex = visibleIndex < visibleEntries.length
                ? Number(visibleEntries[visibleIndex].index)
                : -1
            var isStrongestShift = channelIndex === strongestShiftIndex
            ctx.strokeStyle = isStrongestShift && shiftWarning
                ? shiftWarning.color
                : inspectionGuideColor()
            ctx.lineWidth = isStrongestShift ? strokeWidth + 0.6 : strokeWidth
            ctx.strokeRect(
                cellX + ctx.lineWidth * 0.5,
                cellY + ctx.lineWidth * 0.5,
                Math.max(1, cellWidth - ctx.lineWidth),
                Math.max(1, cellHeight - ctx.lineWidth)
            )
        }

        if (ctx.restore)
            ctx.restore()
    }

    function drawWaveformAlertFocus(ctx, points, minValue, maxValue, plotLeft, top, plotWidth, plotHeight) {
        var focus = effectiveAlertFocus()
        if (!focus || focus.source !== "Waveform" || !points || points.length === 0 || plotWidth <= 0 || plotHeight <= 0)
            return

        var channelIndex = Number(focus.channelIndex)
        if (!isFinite(channelIndex) || channelIndex < 0 || !isChannelVisible(channelIndex))
            return

        var valueSpan = Math.max(0.0001, maxValue - minValue)
        var focusPointIndex = activeViewportPointIndexByFrameIndex(Number(focus.frameIndex))
        if (focusPointIndex < 0)
            focusPointIndex = points.length - 1

        if (ctx.save)
            ctx.save()

        ctx.strokeStyle = focus.color
        ctx.lineWidth = focus.level === "high" ? 4.2 : 3.4
        ctx.globalAlpha = focus.level === "normal" ? 0.72 : 0.9
        ctx.beginPath()

        var focusX = plotLeft
        var focusY = top + plotHeight * 0.5
        for (var pointIndex = 0; pointIndex < points.length; ++pointIndex) {
            var values = points[pointIndex].values
            var value = values && channelIndex < values.length
                ? Number(values[channelIndex])
                : 0
            var x = plotLeft + (points.length === 1 ? 0.5 : pointIndex / Math.max(1, points.length - 1)) * plotWidth
            var yNorm = (value - minValue) / valueSpan
            var y = top + plotHeight - (yNorm * plotHeight)
            if (pointIndex === focusPointIndex) {
                focusX = x
                focusY = y
            }
            if (pointIndex === 0) {
                ctx.moveTo(x, y)
            } else {
                ctx.lineTo(x, y)
            }
        }
        ctx.stroke()

        ctx.fillStyle = focus.color
        ctx.globalAlpha = 0.95
        ctx.beginPath()
        ctx.arc(focusX, focusY, focus.level === "high" ? 5.8 : 4.8, 0, Math.PI * 2)
        ctx.fill()

        ctx.strokeStyle = focus.color
        ctx.lineWidth = 1.4
        ctx.globalAlpha = backend.darkTheme ? 0.42 : 0.36
        if (ctx.setLineDash)
            ctx.setLineDash([4, 4])
        ctx.beginPath()
        ctx.moveTo(focusX, top)
        ctx.lineTo(focusX, top + plotHeight)
        ctx.stroke()

        if (ctx.restore)
            ctx.restore()
    }

    function drawHeatmapAlertFocus(ctx, plotLeft, top, cellWidth, cellHeight, visibleChannels, frameCount) {
        var focus = effectiveAlertFocus()
        if (!focus || focus.source !== "C-scan" || !visibleChannels || visibleChannels.length === 0 || frameCount <= 0 || cellWidth <= 0 || cellHeight <= 0)
            return

        var focusFrameIndex = isFinite(Number(focus.viewportFrameIndex))
            ? Number(focus.viewportFrameIndex)
            : activeViewportPointIndexByFrameIndex(Number(focus.frameIndex))
        var focusChannelIndex = Number(focus.channelIndex)
        if (!isFinite(focusFrameIndex) || focusFrameIndex < 0 || focusFrameIndex >= frameCount || !isFinite(focusChannelIndex))
            return

        var focusRow = -1
        for (var visibleIndex = 0; visibleIndex < visibleChannels.length; ++visibleIndex) {
            if (Number(visibleChannels[visibleIndex].index) === focusChannelIndex) {
                focusRow = visibleIndex
                break
            }
        }
        if (focusRow < 0)
            return

        if (ctx.save)
            ctx.save()

        var x = plotLeft + focusFrameIndex * cellWidth
        var y = top + focusRow * cellHeight
        ctx.strokeStyle = focus.color
        ctx.lineWidth = focus.level === "high" ? 3.0 : 2.2
        ctx.strokeRect(
            x + ctx.lineWidth * 0.5,
            y + ctx.lineWidth * 0.5,
            Math.max(1, cellWidth - ctx.lineWidth),
            Math.max(1, cellHeight - ctx.lineWidth)
        )

        ctx.globalAlpha = backend.darkTheme ? 0.28 : 0.22
        ctx.fillStyle = focus.color
        ctx.fillRect(plotLeft, y, cellWidth * frameCount, cellHeight)

        ctx.globalAlpha = 0.9
        ctx.strokeStyle = focus.color
        ctx.lineWidth = 1.5
        if (ctx.setLineDash)
            ctx.setLineDash([4, 4])
        ctx.beginPath()
        ctx.moveTo(x + cellWidth / 2, top)
        ctx.lineTo(x + cellWidth / 2, top + cellHeight * visibleChannels.length)
        ctx.stroke()

        if (ctx.restore)
            ctx.restore()
    }

    function clearInspection() {
        if (inspectionShiftFocusIsPinned())
            clearPinnedAlertFocus()

        inspectionFrameIndex = -1
    }

    function syncInspectionSelection() {
        if (inspectionFrameIndex < 0)
            return

        if (!activeInspectionPoint())
            inspectionFrameIndex = -1
    }

    function setInspectionFromPlotX(canvasX, plotLeft, plotWidth) {
        var points = activeViewportPoints()
        if (!points || points.length === 0 || plotWidth <= 0) {
            inspectionFrameIndex = -1
            return
        }

        var normalized = (canvasX - plotLeft) / Math.max(1, plotWidth)
        normalized = Math.max(0, Math.min(1, normalized))
        var pointIndex = Math.round(normalized * Math.max(0, points.length - 1))
        inspectionFrameIndex = Number(points[pointIndex].frameIndex)
    }

    function currentDisplayEmptyText() {
        if (backend.displayShowingHeatmap) {
            if (backend.displayShowingImported) {
                return "Import a CSV session to inspect the C-scan preview."
            }
            return backend.transportRunning
                ? "Waiting for TCP frames to build the live C-scan."
                : "Start live TCP capture to inspect the C-scan preview."
        }

        if (backend.displayShowingImported) {
            return "Import a CSV session to preview playback."
        }
        return backend.transportRunning
            ? "Waiting for TCP frames."
            : "Start live TCP capture to preview frames."
    }

    function currentWaveformEmptyText() {
        if (activeChannelCount() > 0 && activeVisibleChannelCount() === 0)
            return "All channels are hidden."

        return currentDisplayEmptyText()
    }

    function currentHeatmapEmptyText() {
        if (activeChannelCount() > 0 && activeVisibleChannelCount() === 0)
            return "All channels are hidden."

        return currentDisplayEmptyText()
    }

    function visibleHeatmapTopLabel() {
        var entries = visibleChannelEntries()
        return entries.length > 0 ? entries[0].label : "CH 1"
    }

    function visibleHeatmapBottomLabel() {
        var entries = visibleChannelEntries()
        if (entries.length > 0)
            return entries[entries.length - 1].label

        return "CH " + Math.max(1, activeChannelCount())
    }

    function waveformPlotMargins() {
        return {
            left: 58,
            top: 16,
            right: 18,
            bottom: 34
        }
    }

    function heatmapPlotMargins() {
        return {
            left: 56,
            top: 16,
            right: 82,
            bottom: 36
        }
    }

    function axisValueLabel(value, stepHint) {
        var numericValue = Number(value)
        if (!isFinite(numericValue))
            return "-"

        var decimals = 2
        var numericStep = Math.abs(Number(stepHint))
        if (isFinite(numericStep) && numericStep > 0) {
            if (numericStep >= 100)
                decimals = 0
            else if (numericStep >= 10)
                decimals = 1
            else if (numericStep >= 1)
                decimals = 2
            else if (numericStep >= 0.1)
                decimals = 3
            else if (numericStep >= 0.01)
                decimals = 4
            else
                decimals = 5
        } else {
            var magnitude = Math.abs(numericValue)
            if (magnitude >= 1000)
                decimals = 0
            else if (magnitude >= 100)
                decimals = 1
        }

        return numericValue.toFixed(decimals)
    }

    function signedAxisValueLabel(value, stepHint) {
        var numericValue = Number(value)
        if (!isFinite(numericValue))
            return "-"

        var label = axisValueLabel(numericValue, stepHint)
        if (numericValue > 0)
            return "+" + label

        return label
    }

    function anomalySeverityThresholds() {
        var highThreshold = 0.68
        var watchThreshold = 0.45
        if (displayAnomalySensitivityMode === "high") {
            highThreshold = 0.56
            watchThreshold = 0.32
        } else if (displayAnomalySensitivityMode === "low") {
            highThreshold = 0.82
            watchThreshold = 0.58
        }

        if (backend.importFilterEnabled) {
            highThreshold -= 0.06
            watchThreshold -= 0.06
        }

        if (!backend.displayRangeAutomatic) {
            highThreshold += 0.06
            watchThreshold += 0.04
        }

        if (backend.displayShowingLive) {
            highThreshold += 0.04
            watchThreshold += 0.03
        }

        highThreshold = Math.max(0.34, Math.min(0.9, highThreshold))
        watchThreshold = Math.max(0.2, Math.min(highThreshold - 0.05, watchThreshold))

        return {
            watch: watchThreshold,
            high: highThreshold
        }
    }

    function anomalySeverityLevel(ratio) {
        var numericRatio = Math.abs(Number(ratio))
        if (!isFinite(numericRatio))
            return "normal"

        var thresholds = anomalySeverityThresholds()

        if (numericRatio >= thresholds.high)
            return "high"
        if (numericRatio >= thresholds.watch)
            return "watch"
        return "normal"
    }

    function anomalyThresholdSummary() {
        var thresholds = anomalySeverityThresholds()
        return "Watch >= " + Math.round(thresholds.watch * 100)
            + "% | Alert >= " + Math.round(thresholds.high * 100) + "%"
    }

    function alertFocusThresholdSummary() {
        var focus = effectiveAlertFocus()
        var ratio = Math.abs(Number(focus.ratio))
        if (!isFinite(ratio))
            ratio = 0

        return Math.round(ratio * 100) + "% of basis | " + anomalyThresholdSummary()
    }

    function alertFocusThresholdDistanceSummary() {
        var focus = effectiveAlertFocus()
        var ratio = Math.abs(Number(focus.ratio))
        if (!isFinite(ratio))
            ratio = 0

        var thresholds = anomalySeverityThresholds()
        if (ratio >= thresholds.high) {
            return "+" + Math.round((ratio - thresholds.high) * 100)
                + "% past Alert"
        }

        if (ratio >= thresholds.watch) {
            return "+" + Math.round((ratio - thresholds.watch) * 100)
                + "% past Watch | "
                + Math.round((thresholds.high - ratio) * 100)
                + "% to Alert"
        }

        return Math.round((thresholds.watch - ratio) * 100) + "% to Watch"
    }

    function alertFocusThresholdPosition() {
        var focus = effectiveAlertFocus()
        var ratio = Math.abs(Number(focus.ratio))
        if (!isFinite(ratio))
            ratio = 0

        return Math.max(0, Math.min(1, ratio))
    }

    function anomalySeverityColor(level) {
        if (level === "high")
            return backend.darkTheme ? "#fca5a5" : "#b91c1c"
        if (level === "watch")
            return backend.darkTheme ? "#fdba74" : "#c2410c"
        return backend.darkTheme ? "#f8fafc" : "#0f172a"
    }

    function anomalySeveritySurfaceColor(level) {
        if (level === "high")
            return backend.darkTheme ? "#3f0d12" : "#fef2f2"
        if (level === "watch")
            return backend.darkTheme ? "#431407" : "#fff7ed"
        return backend.darkTheme ? "#172554" : "#eff6ff"
    }

    function anomalySeverityRank(level) {
        if (level === "high")
            return 2
        if (level === "watch")
            return 1
        return 0
    }

    function anomalySeverityLabel(level) {
        if (level === "high")
            return "Alert"
        if (level === "watch")
            return "Watch"
        return "Normal"
    }

    function inspectionShiftDeltaColor(delta) {
        var numericDelta = Number(delta)
        if (!isFinite(numericDelta) || numericDelta === 0)
            return backend.darkTheme ? "#cbd5e1" : "#475569"
        return numericDelta > 0
            ? (backend.darkTheme ? "#86efac" : "#15803d")
            : (backend.darkTheme ? "#fca5a5" : "#b91c1c")
    }

    function inspectionShiftSignalColor(level, delta) {
        return level && level !== "normal"
            ? anomalySeverityColor(level)
            : inspectionShiftDeltaColor(delta)
    }

    function inspectionShiftSignalSurfaceColor(level) {
        return level && level !== "normal"
            ? anomalySeveritySurfaceColor(level)
            : (backend.darkTheme ? "#14213d" : "#eff6ff")
    }

    function adaptiveWaveformRangeTickCount(plotHeight) {
        return Math.max(3, Math.min(8, Math.floor(Math.max(0, plotHeight) / 52) + 1))
    }

    function waveformRangeTicks(minValue, maxValue, plotHeight) {
        var ticks = []
        if (!isFinite(Number(minValue)) || !isFinite(Number(maxValue)))
            return ticks

        var tickCount = adaptiveWaveformRangeTickCount(plotHeight)
        var stepHint = tickCount <= 1
            ? 0
            : Math.abs(Number(maxValue) - Number(minValue)) / Math.max(1, tickCount - 1)
        for (var i = 0; i < tickCount; ++i) {
            var ratio = tickCount === 1 ? 0 : i / Math.max(1, tickCount - 1)
            var value = Number(maxValue) - ((Number(maxValue) - Number(minValue)) * ratio)
            ticks.push({
                ratio: ratio,
                value: value,
                label: axisValueLabel(value, stepHint)
            })
        }

        return ticks
    }

    function adaptiveViewportFrameTickCount(plotWidth) {
        var points = activeViewportPoints()
        if (!points || points.length === 0)
            return 0

        if (points.length === 1)
            return 1

        var firstLabel = Number(points[0].frameIndex).toString()
        var lastLabel = Number(points[points.length - 1].frameIndex).toString()
        var widestLabelLength = Math.max(firstLabel.length, lastLabel.length)
        var estimatedLabelWidth = Math.max(32, widestLabelLength * 7.5)
        var minimumSpacing = estimatedLabelWidth + 22
        var candidateTickCount = Math.floor(Math.max(0, plotWidth) / Math.max(1, minimumSpacing)) + 1
        return Math.max(2, Math.min(points.length, Math.min(9, candidateTickCount)))
    }

    function viewportFrameTicks(plotWidth) {
        var points = activeViewportPoints()
        if (!points || points.length === 0)
            return []

        var tickCount = adaptiveViewportFrameTickCount(plotWidth)
        var ticks = []
        var seen = {}
        for (var i = 0; i < tickCount; ++i) {
            var pointIndex = tickCount === 1
                ? 0
                : Math.round((points.length - 1) * i / Math.max(1, tickCount - 1))
            if (seen[pointIndex])
                continue

            seen[pointIndex] = true
            ticks.push({
                pointIndex: pointIndex,
                ratio: points.length === 1 ? 0.5 : pointIndex / Math.max(1, points.length - 1),
                label: Number(points[pointIndex].frameIndex).toString()
            })
        }

        return ticks
    }

    function drawWaveformAxes(ctx, width, height, minValue, maxValue) {
        var margins = waveformPlotMargins()
        var left = margins.left
        var top = margins.top
        var plotWidth = Math.max(1, width - margins.left - margins.right)
        var plotHeight = Math.max(1, height - margins.top - margins.bottom)
        var gridColor = backend.darkTheme ? "#1e293b" : "#e2e8f0"
        var textColor = backend.darkTheme ? "#cbd5e1" : "#334155"
        var tickColor = backend.darkTheme ? "#94a3b8" : "#475569"
        var rangeTicks = waveformRangeTicks(minValue, maxValue, plotHeight)
        var frameTicks = viewportFrameTicks(plotWidth)

        ctx.strokeStyle = gridColor
        ctx.lineWidth = 1
        for (var gridIndex = 0; gridIndex < rangeTicks.length; ++gridIndex) {
            var y = top + plotHeight * rangeTicks[gridIndex].ratio
            ctx.beginPath()
            ctx.moveTo(left, y)
            ctx.lineTo(left + plotWidth, y)
            ctx.stroke()
        }

        ctx.strokeRect(left, top, plotWidth, plotHeight)

        ctx.fillStyle = textColor
        ctx.font = "12px sans-serif"
        ctx.textAlign = "right"
        for (var rangeTickIndex = 0; rangeTickIndex < rangeTicks.length; ++rangeTickIndex) {
            var rangeTick = rangeTicks[rangeTickIndex]
            var tickY = top + plotHeight * rangeTick.ratio
            ctx.fillText(rangeTick.label, left - 8, tickY + 4)
        }

        ctx.textAlign = "center"
        ctx.fillStyle = tickColor
        for (var frameTickIndex = 0; frameTickIndex < frameTicks.length; ++frameTickIndex) {
            var frameTick = frameTicks[frameTickIndex]
            var tickX = left + (plotWidth * frameTick.ratio)
            ctx.beginPath()
            ctx.moveTo(tickX, top + plotHeight)
            ctx.lineTo(tickX, top + plotHeight + 5)
            ctx.stroke()
            ctx.fillText(frameTick.label, tickX, top + plotHeight + 18)
        }

        ctx.fillStyle = textColor
        ctx.textAlign = "left"
        ctx.fillText("Frame", left, height - 8)
        ctx.textAlign = "right"
        ctx.fillText("Value", left - 8, top - 2)
    }

    function drawHeatmapAxes(ctx, width, height, minValue, maxValue) {
        var margins = heatmapPlotMargins()
        var left = margins.left
        var top = margins.top
        var right = margins.right
        var plotWidth = Math.max(1, width - margins.left - margins.right)
        var plotHeight = Math.max(1, height - margins.top - margins.bottom)
        var frameTicks = viewportFrameTicks(plotWidth)
        var rangeStepHint = Math.abs(Number(maxValue) - Number(minValue))

        ctx.fillStyle = backend.darkTheme ? "#cbd5e1" : "#334155"
        ctx.font = "12px sans-serif"
        ctx.textAlign = "left"
        ctx.fillText(visibleHeatmapTopLabel(), 6, top + 12)
        ctx.fillText(visibleHeatmapBottomLabel(), 6, top + plotHeight - 4)
        ctx.fillText("min " + axisValueLabel(minValue, rangeStepHint), left, height - 6)
        ctx.fillText("max " + axisValueLabel(maxValue, rangeStepHint), width - right + 4, top + 12)

        ctx.textAlign = "center"
        for (var frameTickIndex = 0; frameTickIndex < frameTicks.length; ++frameTickIndex) {
            var frameTick = frameTicks[frameTickIndex]
            var tickX = left + (plotWidth * frameTick.ratio)
            ctx.beginPath()
            ctx.moveTo(tickX, top + plotHeight)
            ctx.lineTo(tickX, top + plotHeight + 5)
            ctx.stroke()
            ctx.fillText(frameTick.label, tickX, top + plotHeight + 18)
        }
    }

    function displayedValueEntries() {
        var values = displayedFrameValues()
        var currentValues = activeCurrentFrameValues()
        var inspecting = !!activeInspectionPoint()
        var entries = visibleChannelEntries()
        var filteredEntries = []

        if (!values || entries.length === 0)
            return filteredEntries

        for (var i = 0; i < entries.length; ++i) {
            var channelIndex = Number(entries[i].index)
            var hasDisplayedValue = channelIndex < values.length
            var hasCurrentValue = currentValues && channelIndex < currentValues.length
            var displayedValue = hasDisplayedValue ? Number(values[channelIndex]) : 0
            var currentValue = hasCurrentValue ? Number(currentValues[channelIndex]) : 0
            var canCompareToCurrent = inspecting
                && hasDisplayedValue
                && hasCurrentValue
                && isFinite(displayedValue)
                && isFinite(currentValue)
            filteredEntries.push({
                index: channelIndex,
                label: entries[i].label || ("CH " + (channelIndex + 1)),
                color: entries[i].color || channelColor(channelIndex),
                value: displayedValue,
                referenceValue: currentValue,
                deltaFromCurrent: canCompareToCurrent
                    ? displayedValue - currentValue
                    : 0,
                comparingToCurrent: canCompareToCurrent
            })
        }

        return filteredEntries
    }

    function displayedOutlierChannelIndex() {
        var stats = displayedValueStats()
        return stats && stats.outlier ? Number(stats.outlier.index) : -1
    }

    function displayedInspectionShiftEntry() {
        var entries = displayedValueEntries()
        if (!entries || entries.length === 0)
            return null

        var strongest = null
        for (var i = 0; i < entries.length; ++i) {
            if (!entries[i].comparingToCurrent)
                continue

            var numericDelta = Number(entries[i].deltaFromCurrent)
            if (!isFinite(numericDelta))
                continue

            if (!strongest || Math.abs(numericDelta) > Math.abs(Number(strongest.deltaFromCurrent)))
                strongest = entries[i]
        }

        return strongest
    }

    function inspectionShiftWarning() {
        var strongest = displayedInspectionShiftEntry()
        if (!strongest)
            return null

        var stats = displayedValueStats()
        var rangeScale = stats
            ? Math.max(0.0001, Math.abs(Number(stats.spread)))
            : Math.max(0.0001, Math.abs(Number(strongest.referenceValue)))
        var ratio = Math.abs(Number(strongest.deltaFromCurrent)) / rangeScale
        var level = anomalySeverityLevel(ratio)
        return {
            level: level,
            ratio: ratio,
            strongest: strongest,
            color: inspectionShiftSignalColor(level, strongest.deltaFromCurrent),
            surfaceColor: inspectionShiftSignalSurfaceColor(level),
            label: level === "high"
                ? "Strong shift"
                : (level === "watch" ? "Watch shift" : "Shift")
        }
    }

    function displayedValueStats() {
        var entries = displayedValueEntries()
        if (!entries || entries.length === 0)
            return null

        var minimum = entries[0]
        var maximum = entries[0]
        var sum = 0
        var validCount = 0
        for (var i = 0; i < entries.length; ++i) {
            var numericValue = Number(entries[i].value)
            if (!isFinite(numericValue))
                continue

            sum += numericValue
            validCount += 1
            if (numericValue < Number(minimum.value))
                minimum = entries[i]
            if (numericValue > Number(maximum.value))
                maximum = entries[i]
        }

        if (validCount <= 0)
            return null

        var minimumValue = Number(minimum.value)
        var maximumValue = Number(maximum.value)
        var mean = sum / validCount
        var positiveDelta = maximumValue - mean
        var negativeDelta = mean - minimumValue
        var outlier = positiveDelta >= negativeDelta ? maximum : minimum
        var outlierDelta = Number(outlier.value) - mean

        return {
            minimum: minimum,
            maximum: maximum,
            mean: mean,
            spread: maximumValue - minimumValue,
            outlier: outlier,
            outlierDelta: outlierDelta
        }
    }

    function viewportChannelBaselineStats() {
        var points = activeViewportPoints()
        var entries = visibleChannelEntries()
        var currentValues = displayedFrameValues()
        if (!points || points.length === 0 || entries.length === 0 || !currentValues)
            return null

        var baselines = []
        var strongest = null
        for (var i = 0; i < entries.length; ++i) {
            var channelIndex = Number(entries[i].index)
            var sum = 0
            var count = 0
            for (var pointIndex = 0; pointIndex < points.length; ++pointIndex) {
                var values = points[pointIndex].values
                if (!values || channelIndex >= values.length)
                    continue

                var numericValue = Number(values[channelIndex])
                if (!isFinite(numericValue))
                    continue

                sum += numericValue
                count += 1
            }

            if (count <= 0)
                continue

            var baseline = sum / count
            var currentValue = channelIndex < currentValues.length
                ? Number(currentValues[channelIndex])
                : 0
            var delta = currentValue - baseline
            var entry = {
                index: channelIndex,
                label: entries[i].label || ("CH " + (channelIndex + 1)),
                color: entries[i].color || channelColor(channelIndex),
                baseline: baseline,
                value: currentValue,
                delta: delta
            }
            baselines.push(entry)

            if (!strongest || Math.abs(delta) > Math.abs(Number(strongest.delta)))
                strongest = entry
        }

        if (!strongest || baselines.length === 0)
            return null

        var maxAbsDelta = 0
        for (var baselineIndex = 0; baselineIndex < baselines.length; ++baselineIndex)
            maxAbsDelta = Math.max(maxAbsDelta, Math.abs(Number(baselines[baselineIndex].delta)))

        return {
            strongest: strongest,
            maxAbsDelta: maxAbsDelta,
            baselines: baselines
        }
    }

    function waveformOutlierWarning() {
        var stats = displayedValueStats()
        if (!stats)
            return null

        var ratio = Math.abs(Number(stats.outlierDelta)) / Math.max(0.0001, Math.abs(Number(stats.spread)))
        var level = anomalySeverityLevel(ratio)
        return {
            level: level,
            ratio: ratio,
            color: anomalySeverityColor(level),
            surfaceColor: anomalySeveritySurfaceColor(level),
            label: level === "high"
                ? "Strong outlier"
                : (level === "watch" ? "Watch outlier" : "Outlier")
        }
    }

    function waveformBaselineWarning() {
        var baselineStats = viewportChannelBaselineStats()
        if (!baselineStats)
            return null

        var displayedStats = displayedValueStats()
        var rangeScale = displayedStats
            ? Math.max(0.0001, Math.abs(Number(displayedStats.spread)))
            : Math.max(0.0001, Math.abs(Number(baselineStats.maxAbsDelta)))
        var ratio = Math.abs(Number(baselineStats.strongest.delta)) / rangeScale
        var level = anomalySeverityLevel(ratio)
        return {
            level: level,
            ratio: ratio,
            color: anomalySeverityColor(level),
            strongest: baselineStats.strongest,
            label: level === "high"
                ? "Strong drift"
                : (level === "watch" ? "Watch drift" : "Drift")
        }
    }

    function waveformDriftChannelIndex() {
        var baselineWarning = waveformBaselineWarning()
        return baselineWarning && baselineWarning.strongest
            ? Number(baselineWarning.strongest.index)
            : -1
    }

    function waveformDriftBaselineEntry() {
        var baselineWarning = waveformBaselineWarning()
        return baselineWarning && baselineWarning.strongest
            ? baselineWarning.strongest
            : null
    }

    function dominantDisplayedValueEntry() {
        var entries = displayedValueEntries()
        if (!entries || entries.length === 0)
            return null

        var dominantEntry = entries[0]
        var dominantMagnitude = Math.abs(Number(dominantEntry.value))
        for (var i = 1; i < entries.length; ++i) {
            var magnitude = Math.abs(Number(entries[i].value))
            if (magnitude > dominantMagnitude) {
                dominantEntry = entries[i]
                dominantMagnitude = magnitude
            }
        }

        return dominantEntry
    }

    function activeViewportHeatmapExtremes() {
        var heatmapSlice = activeViewportHeatmapSlice()
        var visibleChannels = visibleChannelEntries()
        var channelCount = activeHeatmapChannelCount()
        var values = heatmapSlice.values
        if (!values || values.length === 0 || visibleChannels.length === 0 || channelCount <= 0 || heatmapSlice.frameCount <= 0)
            return null

        var minimum = null
        var maximum = null
        var sum = 0
        var count = 0
        for (var frameIndex = 0; frameIndex < heatmapSlice.frameCount; ++frameIndex) {
            for (var visibleIndex = 0; visibleIndex < visibleChannels.length; ++visibleIndex) {
                var channel = Number(visibleChannels[visibleIndex].index)
                var valueIndex = frameIndex * channelCount + channel
                if (valueIndex >= values.length)
                    continue

                var numericValue = Number(values[valueIndex])
                if (!isFinite(numericValue))
                    continue

                sum += numericValue
                count += 1

                var cell = {
                    frameIndex: frameIndex,
                    frameLabel: activeViewportFrameLabelAt(frameIndex),
                    channelIndex: channel,
                    channelLabel: visibleChannels[visibleIndex].label || ("CH " + (channel + 1)),
                    value: numericValue
                }

                if (!minimum || numericValue < minimum.value)
                    minimum = cell
                if (!maximum || numericValue > maximum.value)
                    maximum = cell
            }
        }

        if (!minimum || !maximum || count <= 0)
            return null

        var mean = sum / count
        var minimumValue = Number(minimum.value)
        var maximumValue = Number(maximum.value)

        return {
            minimum: minimum,
            maximum: maximum,
            mean: mean,
            spread: maximumValue - minimumValue,
            hotspotDelta: maximumValue - mean,
            coldspotDelta: minimumValue - mean
        }
    }

    function heatmapContrastWarning() {
        var extremes = activeViewportHeatmapExtremes()
        if (!extremes)
            return null

        var ratio = Math.max(
            Math.abs(Number(extremes.hotspotDelta)),
            Math.abs(Number(extremes.coldspotDelta))
        ) / Math.max(0.0001, Math.abs(Number(extremes.spread)))
        var level = anomalySeverityLevel(ratio)
        return {
            level: level,
            ratio: ratio,
            color: anomalySeverityColor(level),
            label: level === "high"
                ? "Strong contrast"
                : (level === "watch" ? "Watch contrast" : "Contrast")
        }
    }

    function currentAlertFocus() {
        var candidates = []
        var rangeStepHint = Math.abs(backend.displayActiveRangeMax - backend.displayActiveRangeMin)
        var stats = displayedValueStats()
        var outlierWarning = waveformOutlierWarning()
        if (stats && outlierWarning) {
            candidates.push({
                source: "Waveform",
                title: outlierWarning.level !== "normal" ? outlierWarning.label : "Waveform outlier",
                detail: stats.outlier.label + " "
                    + signedAxisValueLabel(stats.outlierDelta, Math.max(rangeStepHint, Math.abs(Number(stats.spread))))
                    + " vs mean",
                level: outlierWarning.level,
                ratio: outlierWarning.ratio,
                color: outlierWarning.color,
                surfaceColor: outlierWarning.surfaceColor,
                channelIndex: Number(stats.outlier.index),
                frameIndex: currentDisplayedFrameIndex()
            })
        }

        var baselineWarning = waveformBaselineWarning()
        if (baselineWarning && baselineWarning.strongest) {
            candidates.push({
                source: "Waveform",
                title: baselineWarning.level !== "normal" ? baselineWarning.label : "Viewport drift",
                detail: baselineWarning.strongest.label + " "
                    + signedAxisValueLabel(baselineWarning.strongest.delta, rangeStepHint)
                    + " vs viewport mean",
                level: baselineWarning.level,
                ratio: baselineWarning.ratio,
                color: baselineWarning.color,
                surfaceColor: anomalySeveritySurfaceColor(baselineWarning.level),
                channelIndex: Number(baselineWarning.strongest.index),
                frameIndex: currentDisplayedFrameIndex()
            })
        }

        var extremes = activeViewportHeatmapExtremes()
        var contrastWarning = heatmapContrastWarning()
        if (extremes && contrastWarning) {
            var useHotspot = Math.abs(Number(extremes.hotspotDelta)) >= Math.abs(Number(extremes.coldspotDelta))
            var contrastCell = useHotspot ? extremes.maximum : extremes.minimum
            var contrastDelta = useHotspot ? extremes.hotspotDelta : extremes.coldspotDelta
            var heatmapStepHint = Math.abs(Number(extremes.spread))
            candidates.push({
                source: "C-scan",
                title: contrastWarning.level !== "normal" ? contrastWarning.label : "C-scan contrast",
                detail: (useHotspot ? "Hot " : "Cold ") + contrastCell.frameLabel + " "
                    + contrastCell.channelLabel + " "
                    + signedAxisValueLabel(contrastDelta, heatmapStepHint)
                    + " vs mean",
                level: contrastWarning.level,
                ratio: contrastWarning.ratio,
                color: contrastWarning.color,
                surfaceColor: anomalySeveritySurfaceColor(contrastWarning.level),
                channelIndex: Number(contrastCell.channelIndex),
                frameIndex: activeViewportRange().startIndex + Number(contrastCell.frameIndex),
                viewportFrameIndex: Number(contrastCell.frameIndex)
            })
        }

        var shiftWarning = inspectionShiftWarning()
        if (shiftWarning && shiftWarning.strongest) {
            candidates.push({
                source: "Inspect",
                title: shiftWarning.level !== "normal" ? shiftWarning.label : "Inspection shift",
                detail: shiftWarning.strongest.label + " "
                    + signedAxisValueLabel(shiftWarning.strongest.deltaFromCurrent, Math.abs(Number(shiftWarning.strongest.deltaFromCurrent)))
                    + " vs current",
                level: shiftWarning.level,
                ratio: shiftWarning.ratio,
                color: shiftWarning.color,
                surfaceColor: shiftWarning.surfaceColor,
                channelIndex: Number(shiftWarning.strongest.index),
                frameIndex: currentDisplayedFrameIndex(),
                delta: Number(shiftWarning.strongest.deltaFromCurrent)
            })
        }

        if (candidates.length === 0) {
            return {
                source: "Display",
                title: "No active focus",
                detail: currentDisplayEmptyText(),
                level: "normal",
                ratio: 0,
                color: backend.darkTheme ? "#cbd5e1" : "#475569",
                surfaceColor: backend.darkTheme ? "#0f172a" : "#f8fafc"
            }
        }

        candidates.sort(function(left, right) {
            var rankDelta = anomalySeverityRank(right.level) - anomalySeverityRank(left.level)
            if (rankDelta !== 0)
                return rankDelta
            return Math.abs(Number(right.ratio)) - Math.abs(Number(left.ratio))
        })

        return candidates[0]
    }

    function currentAlertFocusSummary() {
        var focus = currentAlertFocus()
        return focus.source + " | " + focus.title
    }

    function effectiveAlertFocus() {
        if (displayAlertFocusPinned && pinnedAlertFocus)
            return reinterpretAlertFocus(pinnedAlertFocus)

        return currentAlertFocus()
    }

    function effectiveAlertFocusSummary() {
        var focus = effectiveAlertFocus()
        return (displayAlertFocusPinned ? "Pinned | " : "") + focus.source + " | " + focus.title
    }

    function cloneAlertFocus(focus) {
        if (!focus)
            return null

        return {
            source: focus.source,
            title: focus.title,
            detail: focus.detail,
            level: focus.level,
            ratio: Number(focus.ratio),
            color: focus.color,
            surfaceColor: focus.surfaceColor,
            pinnedLevel: focus.level,
            pinnedSensitivity: displayAnomalySensitivityLabel(),
            channelIndex: Number(focus.channelIndex),
            frameIndex: Number(focus.frameIndex),
            viewportFrameIndex: Number(focus.viewportFrameIndex),
            delta: Number(focus.delta)
        }
    }

    function reinterpretAlertFocus(focus) {
        if (!focus)
            return null

        var ratio = Number(focus.ratio)
        if (!isFinite(ratio))
            ratio = 0

        var level = anomalySeverityLevel(ratio)
        var delta = Number(focus.delta)
        if (!isFinite(delta))
            delta = 1.0
        var color = focus.source === "Inspect"
            ? inspectionShiftSignalColor(level, delta)
            : anomalySeverityColor(level)
        var surfaceColor = focus.source === "Inspect"
            ? inspectionShiftSignalSurfaceColor(level)
            : anomalySeveritySurfaceColor(level)

        return {
            source: focus.source,
            title: focus.title,
            detail: focus.detail,
            level: level,
            ratio: ratio,
            color: color,
            surfaceColor: surfaceColor,
            pinnedLevel: focus.pinnedLevel || focus.level,
            pinnedSensitivity: focus.pinnedSensitivity || "",
            channelIndex: Number(focus.channelIndex),
            frameIndex: Number(focus.frameIndex),
            viewportFrameIndex: Number(focus.viewportFrameIndex),
            delta: Number(focus.delta)
        }
    }

    function pinnedAlertFocusInterpretationSummary() {
        if (!displayAlertFocusPinned || !pinnedAlertFocus)
            return ""

        var current = effectiveAlertFocus()
        var pinnedLevel = pinnedAlertFocus.pinnedLevel || pinnedAlertFocus.level || "normal"
        var pinnedSensitivity = pinnedAlertFocus.pinnedSensitivity || "Pinned"
        var currentSensitivity = displayAnomalySensitivityLabel()
        var pinnedLabel = anomalySeverityLabel(pinnedLevel)
        var currentLabel = anomalySeverityLabel(current.level)

        if (pinnedLevel === current.level && pinnedSensitivity === currentSensitivity)
            return "Pinned interpretation unchanged"

        if (pinnedLevel === current.level)
            return "Pinned " + pinnedLabel + " | now " + currentSensitivity

        return "Pinned " + pinnedLabel + " (" + pinnedSensitivity + ") -> "
            + currentLabel + " (" + currentSensitivity + ")"
    }

    function pinCurrentAlertFocus() {
        pinnedAlertFocus = cloneAlertFocus(currentAlertFocus())
        displayAlertFocusPinned = !!pinnedAlertFocus
    }

    function currentInspectionShiftFocus() {
        var shiftWarning = inspectionShiftWarning()
        if (!shiftWarning || !shiftWarning.strongest)
            return null

        return {
            source: "Inspect",
            title: shiftWarning.level !== "normal" ? shiftWarning.label : "Inspection shift",
            detail: shiftWarning.strongest.label + " "
                + signedAxisValueLabel(
                    shiftWarning.strongest.deltaFromCurrent,
                    Math.abs(Number(shiftWarning.strongest.deltaFromCurrent))
                )
                + " vs current",
            level: shiftWarning.level,
            ratio: Number(shiftWarning.ratio),
            color: shiftWarning.color,
            surfaceColor: shiftWarning.surfaceColor,
            channelIndex: Number(shiftWarning.strongest.index),
            frameIndex: currentDisplayedFrameIndex(),
            delta: Number(shiftWarning.strongest.deltaFromCurrent)
        }
    }

    function canPinInspectionShiftFocus() {
        return !!currentInspectionShiftFocus()
    }

    function inspectionShiftFocusIsPinned() {
        if (!displayAlertFocusPinned || !pinnedAlertFocus)
            return false

        var focus = currentInspectionShiftFocus()
        if (!focus)
            return false

        return pinnedAlertFocus.source === "Inspect"
            && Number(pinnedAlertFocus.frameIndex) === Number(focus.frameIndex)
            && Number(pinnedAlertFocus.channelIndex) === Number(focus.channelIndex)
    }

    function alertFocusMatchesInspectionShift(focus) {
        var reviewFocus = currentInspectionShiftFocus()
        if (!focus || !reviewFocus)
            return false

        return focus.source === "Inspect"
            && Number(focus.frameIndex) === Number(reviewFocus.frameIndex)
            && Number(focus.channelIndex) === Number(reviewFocus.channelIndex)
    }

    function pinInspectionShiftFocus() {
        if (inspectionShiftFocusIsPinned()) {
            clearPinnedAlertFocus()
            return
        }

        var focus = currentInspectionShiftFocus()
        if (!focus)
            return

        pinnedAlertFocus = cloneAlertFocus(focus)
        displayAlertFocusPinned = !!pinnedAlertFocus
    }

    function inspectionReviewPinStateSummary() {
        if (inspectionShiftFocusIsPinned())
            return "Pinned to review"

        if (canPinInspectionShiftFocus())
            return displayAlertFocusPinned ? "Other focus pinned" : "Ready to pin"

        return displayAlertFocusPinned ? "Pinned focus only" : "No review focus"
    }

    function inspectionReviewFocusAlignmentSummary() {
        var reviewFocus = currentInspectionShiftFocus()
        if (!reviewFocus)
            return displayAlertFocusPinned ? "Pinned focus only" : "No review focus"

        var effectiveFocus = effectiveAlertFocus()
        if (alertFocusMatchesInspectionShift(effectiveFocus))
            return displayAlertFocusPinned ? "Pinned as alert" : "Active alert focus"

        if (displayAlertFocusPinned)
            return "Alert pinned elsewhere"

        return effectiveFocus.source + " leads alert"
    }

    function clearPinnedAlertFocus() {
        displayAlertFocusPinned = false
        pinnedAlertFocus = null
    }

    function focusFrameIndexForInspection(focus) {
        if (!focus)
            return -1

        var frameIndex = Number(focus.frameIndex)
        return isFinite(frameIndex) && frameIndex >= 0 ? frameIndex : -1
    }

    function canInspectAlertFocus() {
        var focus = effectiveAlertFocus()
        return focusFrameIndexForInspection(focus) >= 0
    }

    function inspectEffectiveAlertFocus() {
        var focus = effectiveAlertFocus()
        var frameIndex = focusFrameIndexForInspection(focus)
        if (frameIndex < 0)
            return

        var point = activeFramePointByFrameIndex(frameIndex)
        if (!point)
            return

        inspectionFrameIndex = frameIndex
    }

    function focusInspectionStateSummary() {
        var focus = effectiveAlertFocus()
        var focusFrameIndex = focusFrameIndexForInspection(focus)
        if (focusFrameIndex < 0)
            return displayAlertFocusPinned ? "Pinned focus only" : "Auto focus only"

        if (inspectionFrameIndex === focusFrameIndex)
            return displayAlertFocusPinned ? "Pinned + inspected" : "Focused + inspected"

        return displayAlertFocusPinned ? "Pinned not inspected" : "Focus available"
    }

    function focusChannelIndex() {
        var focus = effectiveAlertFocus()
        var channelIndex = focus ? Number(focus.channelIndex) : -1
        return isFinite(channelIndex) && channelIndex >= 0 ? channelIndex : -1
    }

    function canIsolateFocusChannel() {
        var channelIndex = focusChannelIndex()
        return channelIndex >= 0 && !!activeChannelEntry(channelIndex)
    }

    function focusChannelIsIsolated() {
        var channelIndex = focusChannelIndex()
        if (channelIndex < 0 || activeVisibleChannelCount() !== 1)
            return false

        return isChannelVisible(channelIndex)
    }

    function captureFocusChannelVisibilitySnapshot() {
        var entries = backend.displayChannelEntries
        var snapshot = []
        if (!entries)
            return snapshot

        for (var i = 0; i < entries.length; ++i) {
            snapshot.push({
                index: Number(entries[i].index),
                visible: !!entries[i].visible
            })
        }

        return snapshot
    }

    function hasFocusChannelVisibilitySnapshot() {
        return focusChannelVisibilitySnapshot && focusChannelVisibilitySnapshot.length > 0
    }

    function clearFocusChannelVisibilitySnapshot() {
        focusChannelVisibilitySnapshot = []
    }

    function isolateFocusChannel() {
        var channelIndex = focusChannelIndex()
        if (channelIndex < 0)
            return

        focusChannelVisibilitySnapshot = captureFocusChannelVisibilitySnapshot()
        backend.setAllDisplayChannelsVisible(false)
        backend.setDisplayChannelVisible(channelIndex, true)
    }

    function restoreFocusChannelVisibility() {
        if (!hasFocusChannelVisibilitySnapshot()) {
            backend.setAllDisplayChannelsVisible(true)
            return
        }

        var snapshot = focusChannelVisibilitySnapshot
        clearFocusChannelVisibilitySnapshot()
        for (var i = 0; i < snapshot.length; ++i) {
            backend.setDisplayChannelVisible(Number(snapshot[i].index), !!snapshot[i].visible)
        }
    }

    function syncFocusChannelVisibilitySnapshot() {
        if (!hasFocusChannelVisibilitySnapshot())
            return

        var entries = backend.displayChannelEntries
        if (!entries || entries.length !== focusChannelVisibilitySnapshot.length) {
            clearFocusChannelVisibilitySnapshot()
            return
        }

        var known = {}
        for (var i = 0; i < entries.length; ++i)
            known[Number(entries[i].index)] = true

        for (var snapshotIndex = 0; snapshotIndex < focusChannelVisibilitySnapshot.length; ++snapshotIndex) {
            if (!known[Number(focusChannelVisibilitySnapshot[snapshotIndex].index)]) {
                clearFocusChannelVisibilitySnapshot()
                return
            }
        }
    }

    function focusChannelVisibilitySummary() {
        if (!canIsolateFocusChannel())
            return "No focus channel"

        return focusChannelIsIsolated()
            ? (hasFocusChannelVisibilitySnapshot() ? "Focus isolated | restore previous" : "Focus channel isolated")
            : "Focus channel in " + activeVisibleChannelCount() + " visible"
    }

    function syncPinnedAlertFocus() {
        if (!displayAlertFocusPinned || !pinnedAlertFocus)
            return

        var source = pinnedAlertFocus.source ? pinnedAlertFocus.source.toString() : ""
        if (source === "Waveform" || source === "Inspect") {
            var channelIndex = Number(pinnedAlertFocus.channelIndex)
            if (!isFinite(channelIndex) || !isChannelVisible(channelIndex)) {
                clearPinnedAlertFocus()
                return
            }
        } else if (source === "C-scan") {
            var visibleEntries = visibleChannelEntries()
            var focusChannelIndex = Number(pinnedAlertFocus.channelIndex)
            var found = false
            for (var i = 0; i < visibleEntries.length; ++i) {
                if (Number(visibleEntries[i].index) === focusChannelIndex) {
                    found = true
                    break
                }
            }
            if (!found) {
                clearPinnedAlertFocus()
                return
            }
        }

        if (source === "Inspect" && !activeInspectionPoint()) {
            clearPinnedAlertFocus()
            return
        }
    }

    function alertFocusRelevantToSurface(focus, surface) {
        if (!focus)
            return false

        if (focus.source === "Inspect")
            return true

        if (surface === "waveform")
            return focus.source === "Waveform"

        if (surface === "heatmap")
            return focus.source === "C-scan"

        return false
    }

    function focusCueLabelsForSurface(focus, surface) {
        if (!focus)
            return []

        if (focus.source === "Inspect")
            return ["Review", "Shift level", "Shift", "Inspect"]

        if (surface === "waveform" && focus.source === "Waveform")
            return ["Alert", "Outlier", "Baseline", "Drift", "Peak", "Inspect"]

        if (surface === "heatmap" && focus.source === "C-scan")
            return ["Alert", "Hotspot", "Contrast", "Band", "Inspect"]

        return []
    }

    function cueIsContextual(label) {
        return label === "Visible"
            || label === "Window"
            || label === "Rows"
            || label === "Channels"
            || label === "Filter"
            || label === "Scope"
            || label === "Scale"
            || label === "Spread"
            || label === "Mean"
    }

    function focusAwareCueEntries(surface, cues) {
        var focus = effectiveAlertFocus()
        if (!cues || cues.length === 0)
            return []

        var relevant = alertFocusRelevantToSurface(focus, surface)
        var focusLabels = focusCueLabelsForSurface(focus, surface)
        var decorated = []

        if (focus && relevant) {
            decorated.push({
                label: "Focus",
                value: anomalySeverityLabel(focus.level) + " | " + focus.title,
                color: focus.color,
                surfaceColor: focus.surfaceColor,
                focused: true,
                priority: 4,
                order: -1
            })
        }

        for (var i = 0; i < cues.length; ++i) {
            var cue = cues[i]
            var priority = 0
            if (focus && focusLabels.indexOf(cue.label) >= 0)
                priority = cue.label === "Alert" || cue.label === "Review" ? 3 : 2
            else if (focus && cue.label === "Inspect")
                priority = 1

            decorated.push({
                label: cue.label,
                value: cue.value,
                color: cue.color,
                focused: priority >= 2,
                secondary: relevant && priority === 0 && cueIsContextual(cue.label),
                priority: priority,
                order: i
            })
        }

        decorated.sort(function(left, right) {
            if (right.priority !== left.priority)
                return right.priority - left.priority
            return left.order - right.order
        })

        return decorated
    }

    function waveformComparisonCueEntries() {
        var cues = []
        var range = activeViewportRange()
        if (range.visibleCount > 0)
            cues.push({ label: "Visible", value: range.visibleCount + " frames" })

        cues.push({ label: "Inspect", value: displayedFrameSummary() })
        cues.push({ label: "Channels", value: displayChannelSummary() })
        cues.push({ label: "Filter", value: displayFilterSummary() })

        var rangeStepHint = Math.abs(backend.displayActiveRangeMax - backend.displayActiveRangeMin)
        cues.push({
            label: "Scale",
            value: axisValueLabel(backend.displayActiveRangeMin, rangeStepHint) + " to "
                + axisValueLabel(backend.displayActiveRangeMax, rangeStepHint)
        })

        var dominantEntry = dominantDisplayedValueEntry()
        if (dominantEntry) {
            cues.push({
                label: "Peak",
                value: dominantEntry.label + " " + axisValueLabel(dominantEntry.value, rangeStepHint),
                color: dominantEntry.color
            })
        }

        var stats = displayedValueStats()
        if (stats) {
            cues.push({
                label: "Spread",
                value: axisValueLabel(stats.spread, rangeStepHint) + " (" + stats.minimum.label + " to " + stats.maximum.label + ")"
            })
            cues.push({
                label: "Mean",
                value: axisValueLabel(stats.mean, rangeStepHint)
            })
            cues.push({
                label: "Outlier",
                value: stats.outlier.label + " " + signedAxisValueLabel(stats.outlierDelta, rangeStepHint) + " vs mean",
                color: stats.outlier.color
            })

            var outlierWarning = waveformOutlierWarning()
            if (outlierWarning && outlierWarning.level !== "normal") {
                cues.push({
                    label: "Alert",
                    value: outlierWarning.label + " (" + Math.round(outlierWarning.ratio * 100) + "% spread)",
                    color: outlierWarning.color
                })
            }
        }

        var baselineWarning = waveformBaselineWarning()
        if (baselineWarning) {
            cues.push({
                label: "Drift",
                value: baselineWarning.strongest.label + " "
                    + signedAxisValueLabel(baselineWarning.strongest.delta, rangeStepHint)
                    + " vs viewport mean",
                color: baselineWarning.color
            })

            if (baselineWarning.level !== "normal") {
                cues.push({
                    label: "Baseline",
                    value: baselineWarning.label + " (" + Math.round(baselineWarning.ratio * 100) + "% spread)",
                    color: baselineWarning.color
                })
            }
        }

        var inspectionShift = inspectionShiftWarning()
        if (inspectionShift && inspectionShift.strongest) {
            cues.push({
                label: inspectionShift.level !== "normal" ? "Review" : "Shift",
                value: inspectionShift.strongest.label + " "
                    + signedAxisValueLabel(inspectionShift.strongest.deltaFromCurrent, rangeStepHint)
                    + " vs current",
                color: inspectionShift.color
            })

            if (inspectionShift.level !== "normal") {
                cues.push({
                    label: "Shift level",
                    value: inspectionShift.label + " (" + Math.round(inspectionShift.ratio * 100) + "% spread)",
                    color: inspectionShift.color
                })
            }
        }

        return focusAwareCueEntries("waveform", cues)
    }

    function heatmapComparisonCueEntries() {
        var cues = []
        var heatmapSlice = activeViewportHeatmapSlice()
        if (heatmapSlice.frameCount > 0)
            cues.push({ label: "Window", value: heatmapSlice.frameCount + " frames" })

        if (activeVisibleChannelCount() > 0) {
            cues.push({
                label: "Rows",
                value: activeVisibleChannelCount() + " | " + visibleHeatmapTopLabel() + " -> " + visibleHeatmapBottomLabel()
            })
        } else {
            cues.push({ label: "Rows", value: "No visible rows" })
        }

        cues.push({ label: "Inspect", value: displayedFrameSummary() })
        cues.push({ label: "Filter", value: displayFilterSummary() })
        cues.push({ label: "Scope", value: displayFilterScopeSummary() })

        var extremes = activeViewportHeatmapExtremes()
        if (extremes) {
            var rangeStepHint = Math.abs(extremes.maximum.value - extremes.minimum.value)
            cues.push({
                label: "Band",
                value: axisValueLabel(extremes.minimum.value, rangeStepHint) + " to "
                    + axisValueLabel(extremes.maximum.value, rangeStepHint)
            })
            cues.push({
                label: "Hotspot",
                value: extremes.maximum.frameLabel + " " + extremes.maximum.channelLabel + " "
                    + axisValueLabel(extremes.maximum.value, rangeStepHint),
                color: backend.darkTheme ? "#fdba74" : "#c2410c"
            })
            cues.push({
                label: "Spread",
                value: axisValueLabel(extremes.maximum.value - extremes.minimum.value, rangeStepHint)
            })
            cues.push({
                label: "Contrast",
                value: "hot " + signedAxisValueLabel(extremes.hotspotDelta, rangeStepHint)
                    + ", cold " + signedAxisValueLabel(extremes.coldspotDelta, rangeStepHint)
            })

            var contrastWarning = heatmapContrastWarning()
            if (contrastWarning && contrastWarning.level !== "normal") {
                cues.push({
                    label: "Alert",
                    value: contrastWarning.label + " (" + Math.round(contrastWarning.ratio * 100) + "% spread)",
                    color: contrastWarning.color
                })
            }
        }

        var inspectionShift = inspectionShiftWarning()
        if (inspectionShift && inspectionShift.strongest) {
            cues.push({
                label: inspectionShift.level !== "normal" ? "Review" : "Shift",
                value: inspectionShift.strongest.label + " "
                    + signedAxisValueLabel(inspectionShift.strongest.deltaFromCurrent, 1.0)
                    + " vs current",
                color: inspectionShift.color
            })

            if (inspectionShift.level !== "normal") {
                cues.push({
                    label: "Shift level",
                    value: inspectionShift.label + " (" + Math.round(inspectionShift.ratio * 100) + "% spread)",
                    color: inspectionShift.color
                })
            }
        }

        return focusAwareCueEntries("heatmap", cues)
    }

    function activeHeatmapHotspotCell() {
        var extremes = activeViewportHeatmapExtremes()
        return extremes ? extremes.maximum : null
    }

    function heatmapColor(value, minValue, maxValue) {
        var clampedRange = maxValue - minValue
        var ratio = clampedRange > 0.0001 ? (value - minValue) / clampedRange : 0.5
        ratio = Math.max(0, Math.min(1, ratio))

        var stops = [
            { p: 0.00, c: [0, 0, 127] },
            { p: 0.12, c: [0, 0, 255] },
            { p: 0.30, c: [0, 168, 255] },
            { p: 0.46, c: [0, 229, 255] },
            { p: 0.60, c: [125, 255, 77] },
            { p: 0.74, c: [244, 255, 0] },
            { p: 0.88, c: [255, 154, 0] },
            { p: 1.00, c: [212, 0, 0] }
        ]

        for (var i = 1; i < stops.length; ++i) {
            if (ratio <= stops[i].p) {
                var left = stops[i - 1]
                var right = stops[i]
                var local = (ratio - left.p) / Math.max(0.0001, right.p - left.p)
                var r = Math.round(left.c[0] + (right.c[0] - left.c[0]) * local)
                var g = Math.round(left.c[1] + (right.c[1] - left.c[1]) * local)
                var b = Math.round(left.c[2] + (right.c[2] - left.c[2]) * local)
                return "rgb(" + r + "," + g + "," + b + ")"
            }
        }

        return "rgb(" + stops[stops.length - 1].c.join(",") + ")"
    }

    Connections {
        target: backend

        function onImportedDataChanged() {
            importPathField.text = backend.importedFilePath
            clearFocusChannelVisibilitySnapshot()
            resetDisplayViewport()
            syncInspectionSelection()
            syncPinnedAlertFocus()
        }

        function onImportFilterChanged() {
            cutoffSlider.value = backend.importFilterCutoff
            cutoffField.value = Math.round(backend.importFilterCutoff)
            syncInspectionSelection()
            syncPinnedAlertFocus()
            waveformCanvas.requestPaint()
            heatmapCanvas.requestPaint()
            compareWaveformCanvas.requestPaint()
            compareHeatmapCanvas.requestPaint()
        }

        function onTransportConfigChanged() {
            hostField.text = backend.transportHost
            portField.value = backend.transportPort
            serialEndpointField.text = backend.transportSerialEndpoint
        }

        function onNetworkDiagnosticsChanged() {
            hostField.text = backend.transportHost
        }

        function onTransportStatusChanged() {
            transportStatusLabel.text = backend.transportStatusText.length > 0
                ? backend.transportStatusText
                : "Transport is idle."
        }

        function onTransportLastErrorChanged() {
            transportErrorLabel.text = backend.transportLastError
        }

        function onPlaybackChanged() {
            syncDisplayViewport()
            syncInspectionSelection()
            syncPinnedAlertFocus()
            waveformCanvas.requestPaint()
            heatmapCanvas.requestPaint()
            compareWaveformCanvas.requestPaint()
            compareHeatmapCanvas.requestPaint()
        }

        function onLivePreviewChanged() {
            syncDisplayViewport()
            syncInspectionSelection()
            syncPinnedAlertFocus()
            waveformCanvas.requestPaint()
            heatmapCanvas.requestPaint()
            compareWaveformCanvas.requestPaint()
            compareHeatmapCanvas.requestPaint()
        }

        function onDisplayChannelsChanged() {
            syncFocusChannelVisibilitySnapshot()
            syncPinnedAlertFocus()
            waveformCanvas.requestPaint()
            heatmapCanvas.requestPaint()
            compareWaveformCanvas.requestPaint()
            compareHeatmapCanvas.requestPaint()
        }

        function onDisplaySourceModeChanged() {
            clearFocusChannelVisibilitySnapshot()
            resetDisplayViewport()
            clearInspection()
            clearPinnedAlertFocus()
            waveformCanvas.requestPaint()
            heatmapCanvas.requestPaint()
            compareWaveformCanvas.requestPaint()
            compareHeatmapCanvas.requestPaint()
        }

        function onDisplayLayoutModeChanged() {
            if (!backend.displayShowingCompareLayout) {
                clearFocusChannelVisibilitySnapshot()
                clearPinnedAlertFocus()
            }
            waveformCanvas.requestPaint()
            heatmapCanvas.requestPaint()
            compareWaveformCanvas.requestPaint()
            compareHeatmapCanvas.requestPaint()
        }

        function onDisplayVisualizationModeChanged() {
            syncPinnedAlertFocus()
            waveformCanvas.requestPaint()
            heatmapCanvas.requestPaint()
            compareWaveformCanvas.requestPaint()
            compareHeatmapCanvas.requestPaint()
        }

        function onDisplayRangeChanged() {
            displayRangeMinBox.value = Math.round(backend.displayManualRangeMin)
            displayRangeMaxBox.value = Math.round(backend.displayManualRangeMax)
            syncPinnedAlertFocus()
            waveformCanvas.requestPaint()
            heatmapCanvas.requestPaint()
            compareWaveformCanvas.requestPaint()
            compareHeatmapCanvas.requestPaint()
        }
    }

    onDisplayViewportZoomFactorChanged: {
        syncInspectionSelection()
        syncPinnedAlertFocus()
        waveformCanvas.requestPaint()
        heatmapCanvas.requestPaint()
        compareWaveformCanvas.requestPaint()
        compareHeatmapCanvas.requestPaint()
    }

    onDisplayViewportStartIndexChanged: {
        syncInspectionSelection()
        syncPinnedAlertFocus()
        waveformCanvas.requestPaint()
        heatmapCanvas.requestPaint()
        compareWaveformCanvas.requestPaint()
        compareHeatmapCanvas.requestPaint()
    }

    onDisplayViewportFollowLatestChanged: {
        syncInspectionSelection()
        syncPinnedAlertFocus()
        waveformCanvas.requestPaint()
        heatmapCanvas.requestPaint()
        compareWaveformCanvas.requestPaint()
        compareHeatmapCanvas.requestPaint()
    }

    onInspectionFrameIndexChanged: {
        syncPinnedAlertFocus()
        waveformCanvas.requestPaint()
        heatmapCanvas.requestPaint()
        compareWaveformCanvas.requestPaint()
        compareHeatmapCanvas.requestPaint()
    }

    FileDialog {
        id: csvFileDialog
        title: "Choose CSV Session"
        nameFilters: ["CSV files (*.csv)", "All files (*)"]
        onAccepted: {
            var selected = selectedFile ? selectedFile.toString() : ""
            if (!selected)
                return

            importPathField.text = selected
            backend.importCsvFileUrl(selectedFile)
        }
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            spacing: 12

            Label {
                text: "drawLine Mobile"
                font.pixelSize: 22
                font.bold: true
                Layout.alignment: Qt.AlignVCenter
            }

            Item { Layout.fillWidth: true }

            Label {
                text: "v" + backend.appVersion
                opacity: 0.72
                Layout.alignment: Qt.AlignVCenter
            }
        }
    }

    footer: TabBar {
        id: tabBar
        currentIndex: view.currentIndex

        TabButton { text: "Connect" }
        TabButton { text: "Session" }
        TabButton { text: "Display" }
        TabButton { text: "Settings" }
    }

    SwipeView {
        id: view
        anchors.fill: parent
        currentIndex: tabBar.currentIndex
        clip: true

        Pane {
            padding: 24

            ColumnLayout {
                anchors.fill: parent
                spacing: 16

                Label {
                    text: "Transport setup"
                    font.pixelSize: 28
                    font.bold: true
                }

                RowLayout {
                    spacing: 12

                    Label {
                        text: "Mode"
                        Layout.alignment: Qt.AlignVCenter
                    }

                    ComboBox {
                        id: transportKindBox
                        model: ["tcp", "serial"]
                        currentIndex: backend.transportKind === "serial" ? 1 : 0
                        onActivated: backend.setTransportKind(currentText)
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    radius: 6
                    color: backend.darkTheme ? "#1f2937" : "#e5e7eb"
                    implicitHeight: backend.transportKind === "tcp" ? 392 : 228

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12

                        Label {
                            text: backend.transportKind === "tcp" ? "TCP / Wi-Fi target" : "Desktop serial compatibility"
                            font.pixelSize: 18
                            font.bold: true
                        }

                        TextField {
                            id: hostField
                            visible: backend.transportKind === "tcp"
                            Layout.fillWidth: true
                            placeholderText: "Host IP"
                            text: backend.transportHost
                            onEditingFinished: backend.setTransportHost(text)
                        }

                        SpinBox {
                            id: portField
                            visible: backend.transportKind === "tcp"
                            from: 1
                            to: 65535
                            value: backend.transportPort
                            editable: true
                            onValueModified: backend.setTransportPort(value)
                        }

                        TextField {
                            id: serialEndpointField
                            visible: backend.transportKind === "serial"
                            Layout.fillWidth: true
                            placeholderText: "Serial port name"
                            text: backend.transportSerialEndpoint
                            onEditingFinished: backend.setTransportSerialEndpoint(text)
                        }

                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: backend.transportKind === "tcp"
                                ? "The mobile migration is TCP-first. This shell can now start a shared live TCP listener and preview incoming frames without relying on the desktop QWidget stack."
                                : "Serial stays available as a desktop-focused compatibility path while the shared transport contract grows around the TCP-first mobile direction."
                            opacity: 0.78
                        }

                        Rectangle {
                            visible: backend.transportKind === "tcp"
                            Layout.fillWidth: true
                            implicitHeight: 72
                            radius: 6
                            color: backend.darkTheme ? "#0f172a" : "#f8fafc"
                            border.width: 1
                            border.color: backend.darkTheme ? "#334155" : "#cbd5e1"

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 6

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10

                                    Label {
                                        Layout.fillWidth: true
                                        text: backend.tcpListenerEndpointSummary
                                        font.bold: true
                                        wrapMode: Text.WordWrap
                                    }

                                    Button {
                                        text: "Use local IP"
                                        enabled: backend.preferredLocalIpv4Address.length > 0
                                        onClicked: {
                                            hostField.text = backend.preferredLocalIpv4Address
                                            backend.setTransportHost(backend.preferredLocalIpv4Address)
                                        }
                                    }
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: backend.localIpv4Addresses.length > 0
                                        ? ("Local IPv4 candidates: " + backend.localIpv4Addresses.join(", "))
                                        : "No non-loopback IPv4 address detected yet."
                                    opacity: 0.78
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        RowLayout {
                            visible: backend.transportKind === "tcp"
                            spacing: 12

                            Button {
                                text: backend.transportRunning ? "Stop live capture" : "Start live capture"
                                onClicked: {
                                    if (backend.transportRunning) {
                                        backend.stopLiveCapture()
                                    } else {
                                        backend.startLiveCapture()
                                    }
                                }
                            }

                            Label {
                                text: backend.transportRunning
                                    ? "Listening on " + backend.transportHost + ":" + backend.transportPort
                                    : "Idle"
                                opacity: 0.8
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 20
                            rowSpacing: 8

                            Label { text: "Running"; font.bold: true }
                            Label { text: backend.transportRunning ? "Yes" : "No" }

                            Label { text: "Client connected"; font.bold: true }
                            Label { text: backend.transportClientConnected ? "Yes" : "No" }

                            Label { text: "Received data"; font.bold: true }
                            Label { text: backend.transportHasReceivedData ? "Yes" : "No" }

                            Label { text: "Latest frame"; font.bold: true }
                            Label { text: backend.transportLatestFrameIndex >= 0 ? backend.transportLatestFrameIndex.toString() : "None" }

                            Label { text: "Latest channels"; font.bold: true }
                            Label { text: backend.transportLatestChannelCount > 0 ? backend.transportLatestChannelCount.toString() : "None" }
                        }

                        Label {
                            id: transportStatusLabel
                            Layout.fillWidth: true
                            text: backend.transportStatusText.length > 0 ? backend.transportStatusText : "Transport is idle."
                            wrapMode: Text.WordWrap
                            opacity: 0.85
                        }

                        Label {
                            id: transportErrorLabel
                            Layout.fillWidth: true
                            visible: backend.transportLastError.length > 0
                            text: backend.transportLastError
                            color: "#dc2626"
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }

        Pane {
            padding: 24

            ColumnLayout {
                anchors.fill: parent
                spacing: 16

                Label {
                    text: "Session workspace"
                    font.pixelSize: 28
                    font.bold: true
                }

                Rectangle {
                    Layout.fillWidth: true
                    radius: 6
                    color: backend.darkTheme ? "#111827" : "#f3f4f6"
                    implicitHeight: 288

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12

                        Label {
                            text: "Live session recording"
                            font.pixelSize: 18
                            font.bold: true
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Button {
                                text: "New session"
                                onClicked: backend.startNewLiveSession()
                            }

                            Button {
                                text: "Export CSV snapshot"
                                enabled: backend.liveSessionHasRecordedFrames
                                onClicked: backend.exportLiveSessionSnapshot()
                            }

                            Button {
                                text: "Replay current session"
                                enabled: backend.liveSessionHasRecordedFrames
                                onClicked: backend.importCurrentLiveSession()
                            }

                            Switch {
                                checked: backend.liveRecordingEnabled
                                text: checked ? "Recording on" : "Recording off"
                                onToggled: backend.setLiveRecordingEnabled(checked)
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 20
                            rowSpacing: 10

                            Label { text: "Session file"; font.bold: true }
                            Label {
                                Layout.fillWidth: true
                                text: backend.liveSessionFilePath.length > 0
                                    ? backend.liveSessionFilePath
                                    : "Not prepared"
                                wrapMode: Text.WrapAnywhere
                            }

                            Label { text: "Recorded frames"; font.bold: true }
                            Label { text: backend.liveSessionRecordedFrameCount.toString() }

                            Label { text: "Latest recorded frame"; font.bold: true }
                            Label {
                                text: backend.liveSessionLatestRecordedFrameIndex >= 0
                                    ? backend.liveSessionLatestRecordedFrameIndex.toString()
                                    : "None"
                            }

                            Label { text: "Last exported CSV"; font.bold: true }
                            Label {
                                Layout.fillWidth: true
                                text: backend.liveSessionLastExportedFilePath.length > 0
                                    ? backend.liveSessionLastExportedFilePath
                                    : "None yet"
                                wrapMode: Text.WrapAnywhere
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Button {
                                text: "Replay exported snapshot"
                                enabled: backend.liveSessionLastExportedFilePath.length > 0
                                onClicked: backend.importLastExportedLiveSession()
                            }

                            Label {
                                Layout.fillWidth: true
                                text: backend.liveSessionHasRecordedFrames
                                    ? "The current live capture can now be replayed directly without manually locating the CSV file."
                                    : "Start live capture to accumulate a session that can be replayed or exported."
                                wrapMode: Text.WordWrap
                                opacity: 0.8
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    radius: 6
                    color: backend.darkTheme ? "#111827" : "#f3f4f6"
                    implicitHeight: 304

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12

                        Label {
                            text: "Imported session"
                            font.pixelSize: 18
                            font.bold: true
                        }

                        TextField {
                            id: importPathField
                            Layout.fillWidth: true
                            placeholderText: "Enter a CSV file path"
                            text: backend.importedFilePath
                            selectByMouse: true
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Button {
                                text: "Browse"
                                onClicked: csvFileDialog.open()
                            }

                            Button {
                                text: "Import CSV"
                                onClicked: backend.importCsvFile(importPathField.text)
                            }

                            Button {
                                text: "Clear"
                                onClicked: {
                                    backend.clearImportedData()
                                    importPathField.text = ""
                                }
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 20
                            rowSpacing: 10

                            Label { text: "Imported file"; font.bold: true }
                            Label {
                                Layout.fillWidth: true
                                text: backend.importedFilePath.length > 0 ? backend.importedFilePath : "None"
                                wrapMode: Text.WrapAnywhere
                            }

                            Label { text: "Frame count"; font.bold: true }
                            Label { text: backend.importedFrameCount.toString() }

                            Label { text: "Channel count"; font.bold: true }
                            Label { text: backend.importedChannelCount.toString() }

                            Label { text: "Import status"; font.bold: true }
                            Label {
                                Layout.fillWidth: true
                                text: backend.importedStatusText.length > 0 ? backend.importedStatusText : "No imported CSV loaded."
                                wrapMode: Text.WordWrap
                            }

                            Label { text: "Import error"; font.bold: true }
                            Label {
                                Layout.fillWidth: true
                                text: backend.importedLastError.length > 0 ? backend.importedLastError : "None"
                                wrapMode: Text.WordWrap
                                color: backend.importedLastError.length > 0 ? "#dc2626" : (backend.darkTheme ? "#d1d5db" : "#374151")
                            }

                            Label { text: "Filter enabled"; font.bold: true }
                            Switch {
                                checked: backend.importFilterEnabled
                                onToggled: backend.setImportFilterEnabled(checked)
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 6
                    color: backend.darkTheme ? "#111827" : "#f3f4f6"
                    implicitHeight: 260

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12

                        Label {
                            text: "Recent sessions"
                            font.pixelSize: 18
                            font.bold: true
                        }

                        Label {
                            Layout.fillWidth: true
                            text: "Recent live captures and exported snapshots from the shared CSV directory."
                            wrapMode: Text.WordWrap
                            opacity: 0.78
                        }

                        ScrollView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true

                            Column {
                                width: parent.width
                                spacing: 8

                                Repeater {
                                    model: backend.recentSessionEntries

                                    Rectangle {
                                        width: parent ? parent.width : 0
                                        implicitHeight: 88
                                        radius: 6
                                        color: backend.darkTheme ? "#0f172a" : "#ffffff"
                                        border.width: 1
                                        border.color: modelData.isCurrentLiveSession
                                            ? "#14b8a6"
                                            : (backend.darkTheme ? "#1e293b" : "#cbd5e1")

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.margins: 12
                                            spacing: 12

                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 4

                                                Label {
                                                    Layout.fillWidth: true
                                                    text: modelData.fileName
                                                    font.bold: true
                                                    wrapMode: Text.WrapAnywhere
                                                }

                                                Label {
                                                    Layout.fillWidth: true
                                                    text: modelData.summaryLabel
                                                    wrapMode: Text.WordWrap
                                                    opacity: 0.8
                                                }

                                                Label {
                                                    Layout.fillWidth: true
                                                    text: modelData.path
                                                    wrapMode: Text.WrapAnywhere
                                                    opacity: 0.68
                                                }
                                            }

                                            Button {
                                                text: "Replay"
                                                onClicked: backend.importRecentSession(modelData.path)
                                            }
                                        }
                                    }
                                }

                                Label {
                                    visible: backend.recentSessionEntries.length === 0
                                    width: parent.width
                                    text: "No recent session files are available yet."
                                    horizontalAlignment: Text.AlignHCenter
                                    opacity: 0.7
                                    topPadding: 12
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Label {
                        text: "Filter cutoff"
                        Layout.alignment: Qt.AlignVCenter
                    }

                    Slider {
                        id: cutoffSlider
                        Layout.fillWidth: true
                        from: 1
                        to: 95
                        stepSize: 1
                        value: backend.importFilterCutoff
                        onMoved: backend.setImportFilterCutoff(value)
                        onValueChanged: cutoffField.value = value
                    }

                    SpinBox {
                        id: cutoffField
                        from: 1
                        to: 95
                        value: Math.round(backend.importFilterCutoff)
                        editable: true
                        onValueModified: backend.setImportFilterCutoff(value)
                    }
                }

                Label {
                    Layout.fillWidth: true
                    visible: backend.lastError.length > 0
                    color: "#dc2626"
                    wrapMode: Text.WordWrap
                    text: backend.lastError
                }

                Item { Layout.fillHeight: true }
            }
        }

        Pane {
            padding: 24

            ColumnLayout {
                anchors.fill: parent
                spacing: 16

                Label {
                    text: "Display workspace"
                    font.pixelSize: 28
                    font.bold: true
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 6
                    color: backend.darkTheme ? "#0f172a" : "#f8fafc"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 16

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Label {
                                text: "Source"
                                Layout.alignment: Qt.AlignVCenter
                            }

                            ComboBox {
                                id: displaySourceBox
                                model: [
                                    { value: "imported", label: "Imported playback" },
                                    { value: "live", label: "Live TCP preview" }
                                ]
                                textRole: "label"
                                currentIndex: backend.displayShowingLive ? 1 : 0
                                onActivated: backend.setDisplaySourceMode(model[currentIndex].value)
                            }

                            ComboBox {
                                id: displayVisualizationBox
                                model: [
                                    { value: "waveform", label: "Waveform" },
                                    { value: "heatmap", label: "C-scan" }
                                ]
                                textRole: "label"
                                currentIndex: backend.displayShowingHeatmap ? 1 : 0
                                onActivated: backend.setDisplayVisualizationMode(model[currentIndex].value)
                            }

                            Button {
                                text: "Prev"
                                visible: backend.displayShowingImported
                                enabled: backend.playbackCurrentFrameIndex > 0
                                onClicked: backend.stepPlaybackFrame(-1)
                            }

                            Button {
                                text: "Next"
                                visible: backend.displayShowingImported
                                enabled: backend.playbackCurrentFrameIndex >= 0
                                         && backend.playbackCurrentFrameIndex < backend.playbackLatestFrameIndex
                                onClicked: backend.stepPlaybackFrame(1)
                            }

                            Label {
                                text: displayedFrameSummary()
                                font.pixelSize: 16
                                font.bold: true
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: "Window"
                                Layout.alignment: Qt.AlignVCenter
                            }

                            ComboBox {
                                id: playbackWindowBox
                                visible: backend.displayShowingImported
                                model: [60, 120, 180, 240, 360]
                                currentIndex: Math.max(0, model.indexOf(backend.playbackWindowFrameCount))
                                onActivated: backend.setPlaybackWindowFrameCount(model[currentIndex])
                            }

                            ComboBox {
                                id: liveWindowBox
                                visible: backend.displayShowingLive
                                model: [60, 120, 180, 240, 360]
                                currentIndex: Math.max(0, model.indexOf(backend.livePreviewWindowFrameCount))
                                onActivated: backend.setLivePreviewWindowFrameCount(model[currentIndex])
                            }

                            Button {
                                text: inspectionShiftFocusIsPinned() ? "Clear review" : "Clear inspect"
                                enabled: inspectionFrameIndex >= 0
                                onClicked: clearInspection()
                            }

                            Button {
                                text: displayAlertFocusPinned ? "Pinned focus" : "Pin focus"
                                enabled: backend.displayShowingCompareLayout
                                highlighted: displayAlertFocusPinned
                                onClicked: {
                                    if (displayAlertFocusPinned) {
                                        clearPinnedAlertFocus()
                                    } else {
                                        pinCurrentAlertFocus()
                                    }
                                }
                            }

                            Button {
                                text: "Inspect focus"
                                enabled: backend.displayShowingCompareLayout
                                    && canInspectAlertFocus()
                                    && focusFrameIndexForInspection(effectiveAlertFocus()) !== inspectionFrameIndex
                                onClicked: inspectEffectiveAlertFocus()
                            }

                            Button {
                                text: focusChannelIsIsolated() ? "Restore channels" : "Solo focus"
                                enabled: backend.displayShowingCompareLayout && canIsolateFocusChannel()
                                highlighted: focusChannelIsIsolated()
                                onClicked: {
                                    if (focusChannelIsIsolated()) {
                                        restoreFocusChannelVisibility()
                                    } else {
                                        isolateFocusChannel()
                                    }
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Label {
                                text: "Range"
                                Layout.alignment: Qt.AlignVCenter
                            }

                            ComboBox {
                                id: displayRangeModeBox
                                model: [
                                    { value: "auto", label: "Auto" },
                                    { value: "manual", label: "Manual" }
                                ]
                                textRole: "label"
                                currentIndex: backend.displayRangeAutomatic ? 0 : 1
                                onActivated: backend.setDisplayRangeMode(model[currentIndex].value)
                            }

                            Button {
                                text: "Capture current"
                                visible: !backend.displayRangeAutomatic
                                onClicked: backend.captureDisplayRangeFromCurrentSource()
                            }

                            Label {
                                text: "Min"
                                visible: !backend.displayRangeAutomatic
                                Layout.alignment: Qt.AlignVCenter
                            }

                            SpinBox {
                                id: displayRangeMinBox
                                visible: !backend.displayRangeAutomatic
                                from: -100000
                                to: 100000
                                stepSize: 1
                                editable: true
                                value: Math.round(backend.displayManualRangeMin)
                                onValueModified: backend.setDisplayManualRangeMin(value)
                            }

                            Label {
                                text: "Max"
                                visible: !backend.displayRangeAutomatic
                                Layout.alignment: Qt.AlignVCenter
                            }

                            SpinBox {
                                id: displayRangeMaxBox
                                visible: !backend.displayRangeAutomatic
                                from: -100000
                                to: 100000
                                stepSize: 1
                                editable: true
                                value: Math.round(backend.displayManualRangeMax)
                                onValueModified: backend.setDisplayManualRangeMax(value)
                            }

                            Label {
                                Layout.fillWidth: true
                                text: backend.displayRangeAutomatic
                                    ? ("Auto " + backend.displayAutoRangeMin.toFixed(2) + " to " + backend.displayAutoRangeMax.toFixed(2))
                                    : ("Manual " + backend.displayManualRangeMin.toFixed(2) + " to " + backend.displayManualRangeMax.toFixed(2))
                                wrapMode: Text.WordWrap
                                opacity: 0.8
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Label {
                                text: "Viewport"
                                Layout.alignment: Qt.AlignVCenter
                            }

                            ComboBox {
                                id: displayViewportZoomBox
                                model: [
                                    { value: 1.0, label: "Full" },
                                    { value: 2.0, label: "2x" },
                                    { value: 4.0, label: "4x" },
                                    { value: 8.0, label: "8x" }
                                ]
                                textRole: "label"
                                currentIndex: {
                                    for (var i = 0; i < model.length; ++i) {
                                        if (Math.abs(model[i].value - displayViewportZoomFactor) < 0.001)
                                            return i
                                    }
                                    return 0
                                }
                                onActivated: setDisplayViewportZoomFactor(model[currentIndex].value)
                            }

                            Button {
                                text: "Back"
                                enabled: activeViewportRange().startIndex > 0
                                onClicked: panDisplayViewport(-1)
                            }

                            Button {
                                text: "Forward"
                                enabled: activeViewportRange().endExclusive < activeViewportRange().totalCount
                                onClicked: panDisplayViewport(1)
                            }

                            Button {
                                text: "Latest"
                                enabled: activeViewportRange().totalCount > 0 && !displayViewportFollowLatest
                                onClicked: focusDisplayViewportLatest()
                            }

                            Button {
                                text: "Reset"
                                enabled: displayViewportZoomFactor > 1.01 || !displayViewportFollowLatest
                                onClicked: resetDisplayViewport()
                            }

                            Label {
                                text: "Alerts"
                                Layout.alignment: Qt.AlignVCenter
                            }

                            ComboBox {
                                id: displayAnomalySensitivityBox
                                model: [
                                    { value: "low", label: "Low" },
                                    { value: "balanced", label: "Balanced" },
                                    { value: "high", label: "High" }
                                ]
                                textRole: "label"
                                currentIndex: {
                                    for (var i = 0; i < model.length; ++i) {
                                        if (model[i].value === displayAnomalySensitivityMode)
                                            return i
                                    }
                                    return 1
                                }
                                onActivated: {
                                    displayAnomalySensitivityMode = model[currentIndex].value
                                    waveformCanvas.requestPaint()
                                    heatmapCanvas.requestPaint()
                                    compareWaveformCanvas.requestPaint()
                                    compareHeatmapCanvas.requestPaint()
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                text: displayViewportSummary()
                                wrapMode: Text.WordWrap
                                opacity: 0.8
                            }
                        }

                        Slider {
                            Layout.fillWidth: true
                            visible: backend.displayShowingImported
                            from: 0
                            to: Math.max(0, backend.playbackLatestFrameIndex)
                            enabled: backend.playbackLatestFrameIndex >= 0
                            value: Math.max(0, backend.playbackCurrentFrameIndex)
                            stepSize: 1
                            onMoved: backend.setPlaybackCurrentFrameIndex(Math.round(value))
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 4
                            columnSpacing: 16
                            rowSpacing: 8

                            Label { text: "Mode"; font.bold: true }
                            Label { text: currentSourceLabel() }

                            Label { text: "Filter"; font.bold: true }
                            Label { text: displayFilterSummary() }

                            Label { text: "Filter scope"; font.bold: true }
                            Label { text: displayFilterScopeSummary() }

                            Label { text: "Filter effect"; font.bold: true }
                            Label { text: displayFilterEffectSummary() }

                            Label { text: "Channels"; font.bold: true }
                            Label {
                                text: activeChannelCount().toString()
                            }

                            Label { text: "Window frames"; font.bold: true }
                            Label {
                                text: activeWindowFrameCount().toString()
                            }

                            Label { text: "Source"; font.bold: true }
                            Label {
                                text: currentSourcePathLabel()
                                Layout.fillWidth: true
                                wrapMode: Text.WrapAnywhere
                            }

                            Label { text: "View"; font.bold: true }
                            Label { text: backend.displayShowingHeatmap ? "C-scan heatmap" : "Waveform" }

                            Label { text: "Layout"; font.bold: true }
                            Label { text: backend.displayShowingCompareLayout ? "Waveform + C-scan" : "Focused view" }

                            Label { text: "Range"; font.bold: true }
                            Label {
                                text: displayRangeSummary()
                            }

                            Label { text: "Alerts"; font.bold: true }
                            Label {
                                text: displayAnomalyBasisLabel()
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                            }

                            Label { text: "Alert thresholds"; font.bold: true }
                            Label {
                                text: anomalyThresholdSummary()
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            radius: 6
                            color: backend.darkTheme ? "#111827" : "#e2e8f0"
                            border.width: 1
                            border.color: backend.darkTheme ? "#1f2937" : "#cbd5e1"
                            implicitHeight: backend.displayChannelEntries.length > 0 ? 108 : 88

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 10

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12

                                    Label {
                                        text: "Channels"
                                        font.pixelSize: 16
                                        font.bold: true
                                    }

                                    Label {
                                        text: backend.displayChannelEntries.length > 0
                                            ? (activeVisibleChannelCount() + " visible / " + backend.displayChannelEntries.length
                                                + " | " + focusChannelVisibilitySummary())
                                            : "No active channels"
                                        opacity: 0.78
                                    }

                                    Item { Layout.fillWidth: true }

                                    Button {
                                        text: "Show all"
                                        enabled: backend.displayChannelEntries.length > 0 && backend.displayAnyChannelHidden
                                        onClicked: {
                                            clearFocusChannelVisibilitySnapshot()
                                            backend.setAllDisplayChannelsVisible(true)
                                        }
                                    }

                                    Button {
                                        text: "Hide all"
                                        enabled: activeVisibleChannelCount() > 0
                                        onClicked: {
                                            clearFocusChannelVisibilitySnapshot()
                                            backend.setAllDisplayChannelsVisible(false)
                                        }
                                    }

                                    Button {
                                        text: focusChannelIsIsolated() ? "Restore focus" : "Solo focus"
                                        enabled: canIsolateFocusChannel()
                                        highlighted: focusChannelIsIsolated()
                                        onClicked: {
                                            if (focusChannelIsIsolated()) {
                                                restoreFocusChannelVisibility()
                                            } else {
                                                isolateFocusChannel()
                                            }
                                        }
                                    }
                                }

                                Label {
                                    visible: backend.displayChannelEntries.length === 0
                                    Layout.fillWidth: true
                                    text: backend.displayShowingImported
                                        ? "Import a CSV session to populate the channel legend."
                                        : "Start live TCP capture to populate the channel legend."
                                    wrapMode: Text.WordWrap
                                    opacity: 0.78
                                }

                                Flickable {
                                    visible: backend.displayChannelEntries.length > 0
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    contentWidth: channelLegendRow.implicitWidth
                                    clip: true
                                    boundsBehavior: Flickable.StopAtBounds

                                    Row {
                                        id: channelLegendRow
                                        spacing: 8

                                        Repeater {
                                            model: backend.displayChannelEntries

                                            Button {
                                                id: channelChip
                                                checkable: true
                                                checked: !!modelData.visible
                                                implicitHeight: 36
                                                implicitWidth: Math.max(104, chipContent.implicitWidth + 20)
                                                onClicked: {
                                                    clearFocusChannelVisibilitySnapshot()
                                                    backend.setDisplayChannelVisible(Number(modelData.index), checked)
                                                }

                                                background: Rectangle {
                                                    radius: 6
                                                    color: channelChip.checked
                                                        ? (backend.darkTheme ? "#0f172a" : "#ffffff")
                                                        : (backend.darkTheme ? "#1f2937" : "#e2e8f0")
                                                    border.width: 1
                                                    border.color: channelChip.checked
                                                        ? modelData.color
                                                        : (backend.darkTheme ? "#334155" : "#cbd5e1")
                                                }

                                                contentItem: Row {
                                                    id: chipContent
                                                    spacing: 8

                                                    Rectangle {
                                                        anchors.verticalCenter: parent.verticalCenter
                                                        width: 10
                                                        height: 10
                                                        radius: 5
                                                        color: modelData.color
                                                        opacity: channelChip.checked ? 1.0 : 0.4
                                                    }

                                                    Label {
                                                        anchors.verticalCenter: parent.verticalCenter
                                                        text: modelData.label
                                                        font.bold: channelChip.checked
                                                        opacity: channelChip.checked ? 1.0 : 0.72
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: 6
                            color: backend.darkTheme ? "#020617" : "#ffffff"
                            border.width: 1
                            border.color: backend.darkTheme ? "#1e293b" : "#cbd5e1"

                            Canvas {
                                id: waveformCanvas
                                visible: backend.displayShowingFocusLayout && backend.displayShowingWaveform
                                anchors.fill: parent
                                anchors.margins: 12

                                onPaint: {
                                    var ctx = getContext("2d")
                                    ctx.reset()

                                    var points = activeViewportPoints()
                                    var channelCount = activeChannelCount()
                                    var width = waveformCanvas.width
                                    var height = waveformCanvas.height
                                    var margins = waveformPlotMargins()
                                    var left = margins.left
                                    var top = margins.top
                                    var plotWidth = Math.max(1, width - margins.left - margins.right)
                                    var plotHeight = Math.max(1, height - margins.top - margins.bottom)

                                    ctx.fillStyle = backend.darkTheme ? "#020617" : "#ffffff"
                                    ctx.fillRect(0, 0, width, height)

                                    if (!points || points.length === 0 || channelCount <= 0 || activeVisibleChannelCount() === 0) {
                                        ctx.fillStyle = backend.darkTheme ? "#94a3b8" : "#475569"
                                        ctx.font = "16px sans-serif"
                                        ctx.textAlign = "center"
                                        ctx.fillText(currentWaveformEmptyText(), width / 2, height / 2)
                                        return
                                    }

                                    var minValue = backend.displayActiveRangeMin
                                    var maxValue = backend.displayActiveRangeMax

                                    drawWaveformAxes(ctx, width, height, minValue, maxValue)

                                    var inspectedIndex = activeInspectionPointIndex()
                                    var inspectedX = 0
                                    if (inspectedIndex >= 0) {
                                        inspectedX = left + (points.length === 1 ? 0.5 : inspectedIndex / Math.max(1, points.length - 1)) * plotWidth
                                        drawInspectionBand(
                                            ctx,
                                            left,
                                            top,
                                            plotWidth,
                                            plotHeight,
                                            inspectedX,
                                            waveformInspectionHighlightWidth(plotWidth, points.length)
                                        )
                                    }

                                    for (var channel = 0; channel < channelCount; ++channel) {
                                        if (!isChannelVisible(channel))
                                            continue

                                        ctx.strokeStyle = channelColor(channel)
                                        ctx.lineWidth = 1.8
                                        ctx.beginPath()
                                        for (var pointIndex = 0; pointIndex < points.length; ++pointIndex) {
                                            var point = points[pointIndex]
                                            var frameValues = point.values
                                            var frameValue = channel < frameValues.length
                                                ? Number(frameValues[channel])
                                                : 0
                                            var x = left + (points.length === 1 ? 0.5 : pointIndex / Math.max(1, points.length - 1)) * plotWidth
                                            var yNorm = (frameValue - minValue) / (maxValue - minValue)
                                            var y = top + plotHeight - (yNorm * plotHeight)
                                            if (pointIndex === 0) {
                                                ctx.moveTo(x, y)
                                            } else {
                                                ctx.lineTo(x, y)
                                            }
                                        }
                                        ctx.stroke()
                                    }

                                    if (inspectedIndex >= 0) {
                                        drawWaveformInspectionSamples(
                                            ctx,
                                            points,
                                            minValue,
                                            maxValue,
                                            left,
                                            top,
                                            plotWidth,
                                            plotHeight,
                                            inspectedIndex
                                        )
                                        drawInspectionCursor(
                                            ctx,
                                            left,
                                            top,
                                            plotWidth,
                                            plotHeight,
                                            inspectedX,
                                            inspectionFrameLabel()
                                        )
                                    }

                                }

                                onWidthChanged: requestPaint()
                                onHeightChanged: requestPaint()

                                TapHandler {
                                    onTapped: function(eventPoint) {
                                        setInspectionFromPlotX(
                                            eventPoint.position.x,
                                            waveformPlotMargins().left,
                                            Math.max(1, waveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                        )
                                    }
                                }

                                PinchHandler {
                                    target: null
                                    minimumScale: 1.0
                                    maximumScale: 16.0
                                    onActiveChanged: {
                                        if (active) {
                                            beginDisplayViewportGesture()
                                        } else {
                                            endDisplayViewportGesture()
                                        }
                                    }
                                    onScaleChanged: function(delta) {
                                        handleViewportPinch(
                                            delta,
                                            centroid.position.x,
                                            waveformPlotMargins().left,
                                            Math.max(1, waveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                        )
                                    }
                                    onTranslationChanged: function(delta) {
                                        handleViewportPan(
                                            delta.x,
                                            Math.max(1, waveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                        )
                                    }
                                }

                                DragHandler {
                                    onActiveChanged: {
                                        if (!active)
                                            return

                                        handleViewportDrag(
                                            active,
                                            centroid.position.x,
                                            0,
                                            waveformPlotMargins().left,
                                            Math.max(1, waveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                        )
                                    }

                                    onCentroidChanged: {
                                        handleViewportDrag(
                                            active,
                                            centroid.position.x,
                                            centroid.scenePressPosition.x - centroid.position.x,
                                            waveformPlotMargins().left,
                                            Math.max(1, waveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                        )
                                    }
                                }
                            }

                            Canvas {
                                id: heatmapCanvas
                                visible: backend.displayShowingFocusLayout && backend.displayShowingHeatmap
                                anchors.fill: parent
                                anchors.margins: 12

                                onPaint: {
                                    var ctx = getContext("2d")
                                    ctx.reset()

                                    var heatmapSlice = activeViewportHeatmapSlice()
                                    var frameCount = heatmapSlice.frameCount
                                    var channelCount = activeHeatmapChannelCount()
                                    var values = heatmapSlice.values
                                    var minValue = activeHeatmapValueMin()
                                    var maxValue = activeHeatmapValueMax()
                                    var width = heatmapCanvas.width
                                    var height = heatmapCanvas.height
                                    var margins = heatmapPlotMargins()
                                    var left = margins.left
                                    var top = margins.top
                                    var right = margins.right
                                    var bottom = margins.bottom
                                    var plotWidth = Math.max(1, width - left - right)
                                    var plotHeight = Math.max(1, height - top - bottom)

                                    ctx.fillStyle = backend.darkTheme ? "#020617" : "#ffffff"
                                    ctx.fillRect(0, 0, width, height)

                                    var visibleChannels = visibleChannelEntries()
                                    var visibleChannelCount = visibleChannels.length

                                    if (!values || values.length === 0 || channelCount <= 0 || frameCount <= 0 || visibleChannelCount <= 0) {
                                        ctx.fillStyle = backend.darkTheme ? "#94a3b8" : "#475569"
                                        ctx.font = "16px sans-serif"
                                        ctx.textAlign = "center"
                                        ctx.fillText(currentHeatmapEmptyText(), width / 2, height / 2)
                                        return
                                    }

                                    var cellWidth = plotWidth / frameCount
                                    var cellHeight = plotHeight / visibleChannelCount

                                    for (var frameIndex = 0; frameIndex < frameCount; ++frameIndex) {
                                        for (var visibleIndex = 0; visibleIndex < visibleChannelCount; ++visibleIndex) {
                                            var channel = Number(visibleChannels[visibleIndex].index)
                                            var valueIndex = frameIndex * channelCount + channel
                                            var value = valueIndex < values.length
                                                ? Number(values[valueIndex])
                                                : minValue
                                            ctx.fillStyle = heatmapColor(value, minValue, maxValue)
                                            ctx.fillRect(
                                                left + frameIndex * cellWidth,
                                                top + visibleIndex * cellHeight,
                                                Math.max(1, cellWidth + 0.25),
                                                Math.max(1, cellHeight + 0.25)
                                            )
                                        }
                                    }

                                    ctx.strokeStyle = backend.darkTheme ? "#1e293b" : "#cbd5e1"
                                    ctx.lineWidth = 1
                                    ctx.strokeRect(left, top, plotWidth, plotHeight)

                                    var inspectedIndex = activeInspectionPointIndex()
                                    var inspectedX = 0
                                    if (inspectedIndex >= 0) {
                                        inspectedX = left + ((Number(inspectedIndex) + 0.5) / Math.max(1, frameCount)) * plotWidth
                                        drawInspectionBand(
                                            ctx,
                                            left,
                                            top,
                                            plotWidth,
                                            plotHeight,
                                            inspectedX,
                                            Math.max(10, Math.min(plotWidth, cellWidth))
                                        )
                                        drawHeatmapInspectionCells(
                                            ctx,
                                            left,
                                            top,
                                            cellWidth,
                                            cellHeight,
                                            visibleChannelCount,
                                            inspectedIndex
                                        )
                                        drawInspectionCursor(
                                            ctx,
                                            left,
                                            top,
                                            plotWidth,
                                            plotHeight,
                                            inspectedX,
                                            inspectionFrameLabel()
                                        )
                                    }

                                    drawHeatmapAxes(ctx, width, height, minValue, maxValue)
                                }

                                onWidthChanged: requestPaint()
                                onHeightChanged: requestPaint()

                                TapHandler {
                                    onTapped: function(eventPoint) {
                                        setInspectionFromPlotX(
                                            eventPoint.position.x,
                                            heatmapPlotMargins().left,
                                            Math.max(1, heatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                        )
                                    }
                                }

                                PinchHandler {
                                    target: null
                                    minimumScale: 1.0
                                    maximumScale: 16.0
                                    onActiveChanged: {
                                        if (active) {
                                            beginDisplayViewportGesture()
                                        } else {
                                            endDisplayViewportGesture()
                                        }
                                    }
                                    onScaleChanged: function(delta) {
                                        handleViewportPinch(
                                            delta,
                                            centroid.position.x,
                                            heatmapPlotMargins().left,
                                            Math.max(1, heatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                        )
                                    }
                                    onTranslationChanged: function(delta) {
                                        handleViewportPan(
                                            delta.x,
                                            Math.max(1, heatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                        )
                                    }
                                }

                                DragHandler {
                                    onActiveChanged: {
                                        if (!active)
                                            return

                                        handleViewportDrag(
                                            active,
                                            centroid.position.x,
                                            0,
                                            heatmapPlotMargins().left,
                                            Math.max(1, heatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                        )
                                    }

                                    onCentroidChanged: {
                                        handleViewportDrag(
                                            active,
                                            centroid.position.x,
                                            centroid.scenePressPosition.x - centroid.position.x,
                                            heatmapPlotMargins().left,
                                            Math.max(1, heatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                        )
                                    }
                                }
                            }

                            ColumnLayout {
                                visible: backend.displayShowingCompareLayout
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 12

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 6

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 12

                                        Label {
                                            text: "Comparison summary"
                                            font.pixelSize: 15
                                            font.bold: true
                                        }

                                        Label {
                                            text: backend.displayShowingImported ? "Imported session" : "Live session"
                                            opacity: 0.72
                                        }

                                        Item { Layout.fillWidth: true }

                                        Label {
                                            text: displayedFrameHeader()
                                            opacity: 0.72
                                            horizontalAlignment: Text.AlignRight
                                        }
                                    }

                                    Flickable {
                                        id: compareSummaryStrip
                                        property var summaryEntries: compareSummaryEntries()
                                        Layout.fillWidth: true
                                        implicitHeight: compareSummaryRow.implicitHeight
                                        contentWidth: compareSummaryRow.implicitWidth
                                        contentHeight: compareSummaryRow.implicitHeight
                                        clip: true
                                        boundsBehavior: Flickable.StopAtBounds

                                        Row {
                                            id: compareSummaryRow
                                            spacing: 18

                                            Repeater {
                                                model: compareSummaryStrip.summaryEntries

                                                Row {
                                                    spacing: 18

                                                    Column {
                                                        width: Math.min(220, Math.max(summaryTitle.implicitWidth, summaryValue.implicitWidth))
                                                        spacing: 2

                                                        Label {
                                                            id: summaryTitle
                                                            text: modelData.label
                                                            font.pixelSize: 12
                                                            font.bold: true
                                                            opacity: 0.72
                                                        }

                                                        Label {
                                                            id: summaryValue
                                                            width: parent.width
                                                            text: modelData.value
                                                            font.pixelSize: 13
                                                            color: modelData.color ? modelData.color : (backend.darkTheme ? "#e2e8f0" : "#334155")
                                                            elide: Text.ElideMiddle
                                                        }
                                                    }

                                                    Rectangle {
                                                        width: 1
                                                        height: 32
                                                        radius: 1
                                                        color: backend.darkTheme ? "#1e293b" : "#cbd5e1"
                                                        opacity: index < compareSummaryStrip.summaryEntries.length - 1 ? 1.0 : 0.0
                                                    }
                                                }
                                            }
                                        }
                                    }

                                    Rectangle {
                                        Layout.fillWidth: true
                                        height: 1
                                        color: backend.darkTheme ? "#1e293b" : "#cbd5e1"
                                        opacity: 0.9
                                    }

                                    Rectangle {
                                        Layout.fillWidth: true
                                        radius: 6
                                        property var alertFocus: effectiveAlertFocus()
                                        color: alertFocus.surfaceColor
                                        border.width: 1
                                        border.color: alertFocus.color
                                        implicitHeight: displayAlertFocusPinned ? 104 : 86

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.margins: 12
                                            spacing: 12

                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 4

                                                Label {
                                                    text: "Current alert focus"
                                                    font.pixelSize: 12
                                                    font.bold: true
                                                    color: alertFocus.color
                                                }

                                                Label {
                                                    Layout.fillWidth: true
                                                    text: (displayAlertFocusPinned ? "Pinned | " : "")
                                                        + alertFocus.source + " | " + anomalySeverityLabel(alertFocus.level)
                                                        + " | " + alertFocus.title
                                                    font.pixelSize: 13
                                                    font.bold: true
                                                    color: alertFocus.color
                                                    elide: Text.ElideRight
                                                }

                                                Label {
                                                    Layout.fillWidth: true
                                                    text: alertFocus.detail
                                                    wrapMode: Text.WordWrap
                                                    color: backend.darkTheme ? "#e2e8f0" : "#334155"
                                                }

                                                Label {
                                                    Layout.fillWidth: true
                                                    text: alertFocusThresholdSummary()
                                                    wrapMode: Text.WordWrap
                                                    font.pixelSize: 11
                                                    opacity: 0.78
                                                    color: backend.darkTheme ? "#cbd5e1" : "#475569"
                                                }

                                                Label {
                                                    Layout.fillWidth: true
                                                    text: alertFocusThresholdDistanceSummary()
                                                    wrapMode: Text.WordWrap
                                                    font.pixelSize: 11
                                                    font.bold: true
                                                    color: alertFocus.color
                                                }

                                                Label {
                                                    Layout.fillWidth: true
                                                    visible: displayAlertFocusPinned
                                                    text: pinnedAlertFocusInterpretationSummary()
                                                    wrapMode: Text.WordWrap
                                                    font.pixelSize: 11
                                                    opacity: 0.82
                                                    color: backend.darkTheme ? "#cbd5e1" : "#475569"
                                                }

                                                Item {
                                                    Layout.fillWidth: true
                                                    implicitHeight: 20
                                                    property var thresholds: anomalySeverityThresholds()
                                                    property real focusPosition: alertFocusThresholdPosition()

                                                    Rectangle {
                                                        anchors.left: parent.left
                                                        anchors.right: parent.right
                                                        anchors.verticalCenter: parent.verticalCenter
                                                        height: 6
                                                        radius: 3
                                                        color: backend.darkTheme ? "#1e293b" : "#cbd5e1"
                                                    }

                                                    Rectangle {
                                                        anchors.left: parent.left
                                                        anchors.verticalCenter: parent.verticalCenter
                                                        width: Math.max(0, parent.width * parent.focusPosition)
                                                        height: 6
                                                        radius: 3
                                                        color: alertFocus.color
                                                        opacity: 0.72
                                                    }

                                                    Rectangle {
                                                        x: Math.max(0, Math.min(parent.width - width, parent.width * parent.thresholds.watch - width / 2))
                                                        anchors.verticalCenter: parent.verticalCenter
                                                        width: 2
                                                        height: 14
                                                        radius: 1
                                                        color: backend.darkTheme ? "#fdba74" : "#c2410c"
                                                    }

                                                    Rectangle {
                                                        x: Math.max(0, Math.min(parent.width - width, parent.width * parent.thresholds.high - width / 2))
                                                        anchors.verticalCenter: parent.verticalCenter
                                                        width: 2
                                                        height: 18
                                                        radius: 1
                                                        color: backend.darkTheme ? "#fca5a5" : "#b91c1c"
                                                    }

                                                    Rectangle {
                                                        x: Math.max(0, Math.min(parent.width - width, parent.width * parent.focusPosition - width / 2))
                                                        anchors.verticalCenter: parent.verticalCenter
                                                        width: 10
                                                        height: 10
                                                        radius: 5
                                                        color: alertFocus.color
                                                        border.width: 1
                                                        border.color: backend.darkTheme ? "#020617" : "#ffffff"
                                                    }
                                                }
                                            }

                                            ColumnLayout {
                                                spacing: 6
                                                Layout.alignment: Qt.AlignVCenter

                                                Label {
                                                    text: (displayAlertFocusPinned ? "Pin " : "")
                                                        + Math.round(Math.abs(Number(alertFocus.ratio)) * 100) + "%"
                                                    font.pixelSize: 22
                                                    font.bold: true
                                                    color: alertFocus.color
                                                    Layout.alignment: Qt.AlignRight
                                                }

                                                Label {
                                                    text: anomalySeverityLabel(alertFocus.level)
                                                    font.pixelSize: 11
                                                    font.bold: true
                                                    color: alertFocus.color
                                                    Layout.alignment: Qt.AlignRight
                                                }

                                                Button {
                                                    text: "Inspect focus"
                                                    enabled: canInspectAlertFocus()
                                                        && focusFrameIndexForInspection(alertFocus) !== inspectionFrameIndex
                                                    onClicked: inspectEffectiveAlertFocus()
                                                }

                                                Button {
                                                    text: focusChannelIsIsolated() ? "Restore channels" : "Solo focus"
                                                    enabled: canIsolateFocusChannel()
                                                    highlighted: focusChannelIsIsolated()
                                                    onClicked: {
                                                        if (focusChannelIsIsolated()) {
                                                            restoreFocusChannelVisibility()
                                                        } else {
                                                            isolateFocusChannel()
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: 4
                                    color: backend.darkTheme ? "#020617" : "#ffffff"
                                    border.width: 1
                                    border.color: backend.darkTheme ? "#1e293b" : "#cbd5e1"

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 8

                                        Label {
                                            text: "Waveform comparison view"
                                            font.pixelSize: 15
                                            font.bold: true
                                        }

                                        Flow {
                                            Layout.fillWidth: true
                                            spacing: 14

                                            Repeater {
                                                model: waveformComparisonCueEntries()

                                                Rectangle {
                                                    radius: 5
                                                    color: modelData.surfaceColor
                                                        ? modelData.surfaceColor
                                                        : (modelData.focused
                                                            ? (backend.darkTheme ? "#0f172a" : "#eff6ff")
                                                            : "transparent")
                                                    border.width: modelData.focused ? 1 : 0
                                                    border.color: modelData.color ? modelData.color : (backend.darkTheme ? "#334155" : "#cbd5e1")
                                                    opacity: modelData.secondary ? 0.72 : 1.0
                                                    implicitWidth: waveformCueRow.implicitWidth + (modelData.focused ? 12 : 0)
                                                    implicitHeight: waveformCueRow.implicitHeight + (modelData.focused ? 6 : 0)

                                                    Row {
                                                        id: waveformCueRow
                                                        anchors.centerIn: parent
                                                        spacing: 6

                                                        Label {
                                                            text: modelData.label
                                                            font.pixelSize: 12
                                                            font.bold: true
                                                            opacity: modelData.secondary ? 0.58 : 0.76
                                                        }

                                                        Label {
                                                            text: modelData.value
                                                            font.pixelSize: 12
                                                            font.bold: !!modelData.focused
                                                            color: modelData.color ? modelData.color : (backend.darkTheme ? "#e2e8f0" : "#334155")
                                                        }
                                                    }
                                                }
                                            }
                                        }

                                        Canvas {
                                            id: compareWaveformCanvas
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true

                                            onPaint: {
                                                var ctx = getContext("2d")
                                                ctx.reset()

                                                var points = activeViewportPoints()
                                                var channelCount = activeChannelCount()
                                                var width = compareWaveformCanvas.width
                                                var height = compareWaveformCanvas.height
                                                var margins = waveformPlotMargins()
                                                var left = margins.left
                                                var top = margins.top
                                                var plotWidth = Math.max(1, width - margins.left - margins.right)
                                                var plotHeight = Math.max(1, height - margins.top - margins.bottom)

                                                ctx.fillStyle = backend.darkTheme ? "#020617" : "#ffffff"
                                                ctx.fillRect(0, 0, width, height)

                                                if (!points || points.length === 0 || channelCount <= 0 || activeVisibleChannelCount() === 0) {
                                                    ctx.fillStyle = backend.darkTheme ? "#94a3b8" : "#475569"
                                                    ctx.font = "16px sans-serif"
                                                    ctx.textAlign = "center"
                                                    ctx.fillText(currentWaveformEmptyText(), width / 2, height / 2)
                                                    return
                                                }

                                                var minValue = backend.displayActiveRangeMin
                                                var maxValue = backend.displayActiveRangeMax
                                                var valueSpan = Math.max(0.0001, maxValue - minValue)
                                                var driftChannelIndex = waveformDriftChannelIndex()
                                                var driftWarning = waveformBaselineWarning()
                                                var driftBaseline = waveformDriftBaselineEntry()
                                                var inspectedIndex = activeInspectionPointIndex()
                                                var inspectedX = 0

                                                drawWaveformAxes(ctx, width, height, minValue, maxValue)

                                                var driftBaselineY = top + plotHeight * 0.5
                                                var driftBaselineVisible = false
                                                if (driftBaseline && driftChannelIndex >= 0 && isChannelVisible(driftChannelIndex)) {
                                                    var baselineValue = Number(driftBaseline.baseline)
                                                    if (isFinite(baselineValue)) {
                                                        driftBaselineY = top + plotHeight - ((baselineValue - minValue) / valueSpan) * plotHeight
                                                        driftBaselineVisible = driftBaselineY >= top && driftBaselineY <= top + plotHeight
                                                    }
                                                }

                                                if (inspectedIndex >= 0) {
                                                    inspectedX = left + (points.length === 1 ? 0.5 : inspectedIndex / Math.max(1, points.length - 1)) * plotWidth
                                                    drawInspectionBand(
                                                        ctx,
                                                        left,
                                                        top,
                                                        plotWidth,
                                                        plotHeight,
                                                        inspectedX,
                                                        waveformInspectionHighlightWidth(plotWidth, points.length)
                                                    )
                                                }

                                                if (driftBaselineVisible) {
                                                    if (ctx.save)
                                                        ctx.save()
                                                    ctx.strokeStyle = driftWarning ? driftWarning.color : channelColor(driftChannelIndex)
                                                    ctx.lineWidth = driftWarning && driftWarning.level === "high" ? 1.8 : 1.4
                                                    ctx.globalAlpha = backend.darkTheme ? 0.34 : 0.28
                                                    if (ctx.setLineDash)
                                                        ctx.setLineDash([6, 5])
                                                    ctx.beginPath()
                                                    ctx.moveTo(left, driftBaselineY)
                                                    ctx.lineTo(left + plotWidth, driftBaselineY)
                                                    ctx.stroke()
                                                    if (ctx.setLineDash)
                                                        ctx.setLineDash([])
                                                    if (ctx.restore)
                                                        ctx.restore()
                                                }

                                                for (var channel = 0; channel < channelCount; ++channel) {
                                                    if (!isChannelVisible(channel))
                                                        continue

                                                    ctx.strokeStyle = channelColor(channel)
                                                    ctx.lineWidth = 1.8
                                                    ctx.beginPath()
                                                    for (var pointIndex = 0; pointIndex < points.length; ++pointIndex) {
                                                        var point = points[pointIndex]
                                                        var frameValues = point.values
                                                        var frameValue = channel < frameValues.length
                                                            ? Number(frameValues[channel])
                                                            : 0
                                                        var x = left + (points.length === 1 ? 0.5 : pointIndex / Math.max(1, points.length - 1)) * plotWidth
                                                        var yNorm = (frameValue - minValue) / (maxValue - minValue)
                                                        var y = top + plotHeight - (yNorm * plotHeight)
                                                        if (pointIndex === 0) {
                                                            ctx.moveTo(x, y)
                                                        } else {
                                                            ctx.lineTo(x, y)
                                                        }
                                                    }
                                                    ctx.stroke()
                                                }

                                                if (inspectedIndex >= 0) {
                                                    drawWaveformInspectionSamples(
                                                        ctx,
                                                        points,
                                                        minValue,
                                                        maxValue,
                                                        left,
                                                        top,
                                                        plotWidth,
                                                        plotHeight,
                                                        inspectedIndex
                                                    )
                                                }

                                                drawWaveformAlertFocus(
                                                    ctx,
                                                    points,
                                                    minValue,
                                                    maxValue,
                                                    left,
                                                    top,
                                                    plotWidth,
                                                    plotHeight
                                                )

                                                if (driftChannelIndex >= 0 && isChannelVisible(driftChannelIndex)) {
                                                    ctx.strokeStyle = driftWarning ? driftWarning.color : channelColor(driftChannelIndex)
                                                    ctx.lineWidth = driftWarning && driftWarning.level === "high" ? 3.6 : 3.0
                                                    ctx.beginPath()

                                                    var driftLastX = left
                                                    var driftLastY = top + plotHeight * 0.5
                                                    for (var driftPointIndex = 0; driftPointIndex < points.length; ++driftPointIndex) {
                                                        var driftPoint = points[driftPointIndex]
                                                        var driftValues = driftPoint.values
                                                        var driftValue = driftChannelIndex < driftValues.length
                                                            ? Number(driftValues[driftChannelIndex])
                                                            : 0
                                                        var driftX = left + (points.length === 1 ? 0.5 : driftPointIndex / Math.max(1, points.length - 1)) * plotWidth
                                                        var driftYNorm = (driftValue - minValue) / (maxValue - minValue)
                                                        var driftY = top + plotHeight - (driftYNorm * plotHeight)
                                                        driftLastX = driftX
                                                        driftLastY = driftY
                                                        if (driftPointIndex === 0) {
                                                            ctx.moveTo(driftX, driftY)
                                                        } else {
                                                            ctx.lineTo(driftX, driftY)
                                                        }
                                                    }
                                                    ctx.stroke()

                                                    if (driftBaselineVisible) {
                                                        if (ctx.save)
                                                            ctx.save()
                                                        ctx.strokeStyle = driftWarning ? driftWarning.color : channelColor(driftChannelIndex)
                                                        ctx.lineWidth = driftWarning && driftWarning.level === "high" ? 1.8 : 1.4
                                                        ctx.globalAlpha = backend.darkTheme ? 0.72 : 0.62
                                                        if (ctx.setLineDash)
                                                            ctx.setLineDash([3, 3])
                                                        ctx.beginPath()
                                                        ctx.moveTo(driftLastX, driftBaselineY)
                                                        ctx.lineTo(driftLastX, driftLastY)
                                                        ctx.stroke()
                                                        if (ctx.setLineDash)
                                                            ctx.setLineDash([])
                                                        ctx.fillStyle = driftWarning ? driftWarning.color : channelColor(driftChannelIndex)
                                                        ctx.globalAlpha = backend.darkTheme ? 0.9 : 0.8
                                                        ctx.beginPath()
                                                        ctx.arc(driftLastX, driftBaselineY, driftWarning && driftWarning.level === "high" ? 3.3 : 2.7, 0, Math.PI * 2)
                                                        ctx.fill()
                                                        if (ctx.restore)
                                                            ctx.restore()
                                                    }

                                                    ctx.fillStyle = driftWarning ? driftWarning.color : channelColor(driftChannelIndex)
                                                    ctx.beginPath()
                                                    ctx.arc(driftLastX, driftLastY, driftWarning && driftWarning.level === "high" ? 4.5 : 3.5, 0, Math.PI * 2)
                                                    ctx.fill()
                                                }

                                                if (inspectedIndex >= 0) {
                                                    drawInspectionCursor(
                                                        ctx,
                                                        left,
                                                        top,
                                                        plotWidth,
                                                        plotHeight,
                                                        inspectedX,
                                                        inspectionFrameLabel()
                                                    )
                                                }

                                            }

                                            onWidthChanged: requestPaint()
                                            onHeightChanged: requestPaint()

                                            TapHandler {
                                                onTapped: function(eventPoint) {
                                                    setInspectionFromPlotX(
                                                        eventPoint.position.x,
                                                        waveformPlotMargins().left,
                                                        Math.max(1, compareWaveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                                    )
                                                }
                                            }

                                            PinchHandler {
                                                target: null
                                                minimumScale: 1.0
                                                maximumScale: 16.0
                                                onActiveChanged: {
                                                    if (active) {
                                                        beginDisplayViewportGesture()
                                                    } else {
                                                        endDisplayViewportGesture()
                                                    }
                                                }
                                                onScaleChanged: function(delta) {
                                                    handleViewportPinch(
                                                        delta,
                                                        centroid.position.x,
                                                        waveformPlotMargins().left,
                                                        Math.max(1, compareWaveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                                    )
                                                }
                                                onTranslationChanged: function(delta) {
                                                    handleViewportPan(
                                                        delta.x,
                                                        Math.max(1, compareWaveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                                    )
                                                }
                                            }

                                            DragHandler {
                                                onActiveChanged: {
                                                    if (!active)
                                                        return

                                                    handleViewportDrag(
                                                        active,
                                                        centroid.position.x,
                                                        0,
                                                        waveformPlotMargins().left,
                                                        Math.max(1, compareWaveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                                    )
                                                }

                                                onCentroidChanged: {
                                                    handleViewportDrag(
                                                        active,
                                                        centroid.position.x,
                                                        centroid.scenePressPosition.x - centroid.position.x,
                                                        waveformPlotMargins().left,
                                                        Math.max(1, compareWaveformCanvas.width - waveformPlotMargins().left - waveformPlotMargins().right)
                                                    )
                                                }
                                            }
                                        }
                                    }
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: 4
                                    color: backend.darkTheme ? "#020617" : "#ffffff"
                                    border.width: 1
                                    border.color: backend.darkTheme ? "#1e293b" : "#cbd5e1"

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 8

                                        Label {
                                            text: "C-scan comparison view"
                                            font.pixelSize: 15
                                            font.bold: true
                                        }

                                        Flow {
                                            Layout.fillWidth: true
                                            spacing: 14

                                            Repeater {
                                                model: heatmapComparisonCueEntries()

                                                Rectangle {
                                                    radius: 5
                                                    color: modelData.surfaceColor
                                                        ? modelData.surfaceColor
                                                        : (modelData.focused
                                                            ? (backend.darkTheme ? "#0f172a" : "#eff6ff")
                                                            : "transparent")
                                                    border.width: modelData.focused ? 1 : 0
                                                    border.color: modelData.color ? modelData.color : (backend.darkTheme ? "#334155" : "#cbd5e1")
                                                    opacity: modelData.secondary ? 0.72 : 1.0
                                                    implicitWidth: heatmapCueRow.implicitWidth + (modelData.focused ? 12 : 0)
                                                    implicitHeight: heatmapCueRow.implicitHeight + (modelData.focused ? 6 : 0)

                                                    Row {
                                                        id: heatmapCueRow
                                                        anchors.centerIn: parent
                                                        spacing: 6

                                                        Label {
                                                            text: modelData.label
                                                            font.pixelSize: 12
                                                            font.bold: true
                                                            opacity: modelData.secondary ? 0.58 : 0.76
                                                        }

                                                        Label {
                                                            text: modelData.value
                                                            font.pixelSize: 12
                                                            font.bold: !!modelData.focused
                                                            color: modelData.color ? modelData.color : (backend.darkTheme ? "#e2e8f0" : "#334155")
                                                        }
                                                    }
                                                }
                                            }
                                        }

                                        Canvas {
                                            id: compareHeatmapCanvas
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true

                                            onPaint: {
                                                var ctx = getContext("2d")
                                                ctx.reset()

                                                var heatmapSlice = activeViewportHeatmapSlice()
                                                var frameCount = heatmapSlice.frameCount
                                                var channelCount = activeHeatmapChannelCount()
                                                var values = heatmapSlice.values
                                                var minValue = activeHeatmapValueMin()
                                                var maxValue = activeHeatmapValueMax()
                                                var width = compareHeatmapCanvas.width
                                                var height = compareHeatmapCanvas.height
                                                var margins = heatmapPlotMargins()
                                                var left = margins.left
                                                var top = margins.top
                                                var right = margins.right
                                                var bottom = margins.bottom
                                                var plotWidth = Math.max(1, width - left - right)
                                                var plotHeight = Math.max(1, height - top - bottom)

                                                ctx.fillStyle = backend.darkTheme ? "#020617" : "#ffffff"
                                                ctx.fillRect(0, 0, width, height)

                                                var visibleChannels = visibleChannelEntries()
                                                var visibleChannelCount = visibleChannels.length

                                                if (!values || values.length === 0 || channelCount <= 0 || frameCount <= 0 || visibleChannelCount <= 0) {
                                                    ctx.fillStyle = backend.darkTheme ? "#94a3b8" : "#475569"
                                                    ctx.font = "16px sans-serif"
                                                    ctx.textAlign = "center"
                                                    ctx.fillText(currentHeatmapEmptyText(), width / 2, height / 2)
                                                    return
                                                }

                                                var cellWidth = plotWidth / frameCount
                                                var cellHeight = plotHeight / visibleChannelCount

                                                for (var frameIndex = 0; frameIndex < frameCount; ++frameIndex) {
                                                    for (var visibleIndex = 0; visibleIndex < visibleChannelCount; ++visibleIndex) {
                                                        var channel = Number(visibleChannels[visibleIndex].index)
                                                        var valueIndex = frameIndex * channelCount + channel
                                                        var value = valueIndex < values.length
                                                            ? Number(values[valueIndex])
                                                            : minValue
                                                        ctx.fillStyle = heatmapColor(value, minValue, maxValue)
                                                        ctx.fillRect(
                                                            left + frameIndex * cellWidth,
                                                            top + visibleIndex * cellHeight,
                                                            Math.max(1, cellWidth + 0.25),
                                                            Math.max(1, cellHeight + 0.25)
                                                        )
                                                    }
                                                }

                                                ctx.strokeStyle = backend.darkTheme ? "#1e293b" : "#cbd5e1"
                                                ctx.lineWidth = 1
                                                ctx.strokeRect(left, top, plotWidth, plotHeight)

                                                var inspectedIndex = activeInspectionPointIndex()
                                                var inspectedX = 0
                                                if (inspectedIndex >= 0) {
                                                    inspectedX = left + ((Number(inspectedIndex) + 0.5) / Math.max(1, frameCount)) * plotWidth
                                                    drawInspectionBand(
                                                        ctx,
                                                        left,
                                                        top,
                                                        plotWidth,
                                                        plotHeight,
                                                        inspectedX,
                                                        Math.max(10, Math.min(plotWidth, cellWidth))
                                                    )
                                                    drawHeatmapInspectionCells(
                                                        ctx,
                                                        left,
                                                        top,
                                                        cellWidth,
                                                        cellHeight,
                                                        visibleChannelCount,
                                                        inspectedIndex
                                                    )
                                                }

                                                drawHeatmapAlertFocus(
                                                    ctx,
                                                    left,
                                                    top,
                                                    cellWidth,
                                                    cellHeight,
                                                    visibleChannels,
                                                    frameCount
                                                )

                                                var hotspotCell = activeHeatmapHotspotCell()
                                                if (hotspotCell) {
                                                    var hotspotVisibleRow = -1
                                                    for (var visibleRowIndex = 0; visibleRowIndex < visibleChannelCount; ++visibleRowIndex) {
                                                        if (Number(visibleChannels[visibleRowIndex].index) === Number(hotspotCell.channelIndex)) {
                                                            hotspotVisibleRow = visibleRowIndex
                                                            break
                                                        }
                                                    }

                                                    if (hotspotVisibleRow >= 0) {
                                                        var hotspotCenterX = left + (Number(hotspotCell.frameIndex) + 0.5) * cellWidth
                                                        var hotspotCenterY = top + (hotspotVisibleRow + 0.5) * cellHeight
                                                        var markerRadius = Math.max(6, Math.min(cellWidth, cellHeight) * 0.45)
                                                        var contrastWarning = heatmapContrastWarning()

                                                        ctx.strokeStyle = contrastWarning
                                                            ? contrastWarning.color
                                                            : (backend.darkTheme ? "#f8fafc" : "#111827")
                                                        ctx.lineWidth = contrastWarning && contrastWarning.level === "high" ? 2.0 : 1.25
                                                        ctx.beginPath()
                                                        ctx.arc(hotspotCenterX, hotspotCenterY, markerRadius, 0, Math.PI * 2)
                                                        ctx.stroke()

                                                        ctx.beginPath()
                                                        ctx.moveTo(hotspotCenterX - markerRadius, hotspotCenterY)
                                                        ctx.lineTo(hotspotCenterX + markerRadius, hotspotCenterY)
                                                        ctx.moveTo(hotspotCenterX, hotspotCenterY - markerRadius)
                                                        ctx.lineTo(hotspotCenterX, hotspotCenterY + markerRadius)
                                                        ctx.stroke()
                                                    }
                                                }

                                                if (inspectedIndex >= 0) {
                                                    drawInspectionCursor(
                                                        ctx,
                                                        left,
                                                        top,
                                                        plotWidth,
                                                        plotHeight,
                                                        inspectedX,
                                                        inspectionFrameLabel()
                                                    )
                                                }

                                                drawHeatmapAxes(ctx, width, height, minValue, maxValue)
                                            }

                                            onWidthChanged: requestPaint()
                                            onHeightChanged: requestPaint()

                                            TapHandler {
                                                onTapped: function(eventPoint) {
                                                    setInspectionFromPlotX(
                                                        eventPoint.position.x,
                                                        heatmapPlotMargins().left,
                                                        Math.max(1, compareHeatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                                    )
                                                }
                                            }

                                            PinchHandler {
                                                target: null
                                                minimumScale: 1.0
                                                maximumScale: 16.0
                                                onActiveChanged: {
                                                    if (active) {
                                                        beginDisplayViewportGesture()
                                                    } else {
                                                        endDisplayViewportGesture()
                                                    }
                                                }
                                                onScaleChanged: function(delta) {
                                                    handleViewportPinch(
                                                        delta,
                                                        centroid.position.x,
                                                        heatmapPlotMargins().left,
                                                        Math.max(1, compareHeatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                                    )
                                                }
                                                onTranslationChanged: function(delta) {
                                                    handleViewportPan(
                                                        delta.x,
                                                        Math.max(1, compareHeatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                                    )
                                                }
                                            }

                                            DragHandler {
                                                onActiveChanged: {
                                                    if (!active)
                                                        return

                                                    handleViewportDrag(
                                                        active,
                                                        centroid.position.x,
                                                        0,
                                                        heatmapPlotMargins().left,
                                                        Math.max(1, compareHeatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                                    )
                                                }

                                                onCentroidChanged: {
                                                    handleViewportDrag(
                                                        active,
                                                        centroid.position.x,
                                                        centroid.scenePressPosition.x - centroid.position.x,
                                                        heatmapPlotMargins().left,
                                                        Math.max(1, compareHeatmapCanvas.width - heatmapPlotMargins().left - heatmapPlotMargins().right)
                                                    )
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: inspectionReviewSummaryEntries().length > 0 ? 204 : 144
                            radius: 6
                            color: backend.darkTheme ? "#111827" : "#e2e8f0"

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 8

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10

                                    Label {
                                        Layout.fillWidth: true
                                        text: displayedFrameHeader()
                                        font.pixelSize: 18
                                        font.bold: true
                                    }

                                    Button {
                                        text: inspectionShiftFocusIsPinned()
                                            ? "Unpin review"
                                            : "Pin review"
                                        enabled: canPinInspectionShiftFocus()
                                        highlighted: inspectionShiftFocusIsPinned()
                                        onClicked: pinInspectionShiftFocus()
                                    }
                                }

                                Flickable {
                                    id: inspectionReviewStrip
                                    property var reviewEntries: inspectionReviewSummaryEntries()
                                    Layout.fillWidth: true
                                    implicitHeight: reviewEntries.length > 0 ? inspectionReviewRow.implicitHeight : 0
                                    contentWidth: inspectionReviewRow.implicitWidth
                                    contentHeight: inspectionReviewRow.implicitHeight
                                    clip: true
                                    visible: reviewEntries.length > 0
                                    boundsBehavior: Flickable.StopAtBounds

                                    Row {
                                        id: inspectionReviewRow
                                        spacing: 14

                                        Repeater {
                                            model: inspectionReviewStrip.reviewEntries

                                            Rectangle {
                                                width: Math.min(210, Math.max(96, reviewLabel.implicitWidth + reviewValue.implicitWidth + 20))
                                                height: 30
                                                radius: 5
                                                color: backend.darkTheme ? "#0f172a" : "#ffffff"
                                                border.width: modelData.color ? 1.5 : 1
                                                border.color: modelData.color ? modelData.color : (backend.darkTheme ? "#334155" : "#cbd5e1")

                                                Row {
                                                    anchors.centerIn: parent
                                                    spacing: 6

                                                    Label {
                                                        id: reviewLabel
                                                        text: modelData.label
                                                        font.pixelSize: 11
                                                        font.bold: true
                                                        opacity: 0.72
                                                    }

                                                    Label {
                                                        id: reviewValue
                                                        text: modelData.value
                                                        font.pixelSize: 11
                                                        font.bold: !!modelData.color
                                                        color: modelData.color ? modelData.color : (backend.darkTheme ? "#e2e8f0" : "#334155")
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                Flickable {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.minimumHeight: inspectionReviewStrip.visible ? 98 : 78
                                    contentWidth: currentValueRow.implicitWidth
                                    clip: true
                                    visible: displayedValueEntries().length > 0

                                    RowLayout {
                                        id: currentValueRow
                                        spacing: 10

                                        Repeater {
                                            model: displayedValueEntries()

                                            Rectangle {
                                                radius: 6
                                                property var alertFocus: effectiveAlertFocus()
                                                property bool matchesAlertFocus: isFinite(Number(alertFocus.channelIndex))
                                                    && Number(modelData.index) === Number(alertFocus.channelIndex)
                                                property bool isOutlier: Number(modelData.index) === displayedOutlierChannelIndex()
                                                property var outlierWarning: waveformOutlierWarning()
                                                property bool isComparingToCurrent: !!modelData.comparingToCurrent
                                                property var strongestShiftEntry: displayedInspectionShiftEntry()
                                                property var shiftWarning: inspectionShiftWarning()
                                                property bool isStrongestShift: strongestShiftEntry
                                                    && Number(modelData.index) === Number(strongestShiftEntry.index)
                                                color: matchesAlertFocus
                                                    ? alertFocus.surfaceColor
                                                    : (isOutlier
                                                    ? anomalySeveritySurfaceColor(outlierWarning ? outlierWarning.level : "normal")
                                                    : (isStrongestShift
                                                        ? (shiftWarning ? shiftWarning.surfaceColor : (backend.darkTheme ? "#14213d" : "#eff6ff"))
                                                        : (backend.darkTheme ? "#0f172a" : "#ffffff")))
                                                border.width: (matchesAlertFocus || isOutlier || isStrongestShift) ? 2 : 1
                                                border.color: matchesAlertFocus
                                                    ? alertFocus.color
                                                    : (isOutlier
                                                    ? anomalySeverityColor(outlierWarning ? outlierWarning.level : "normal")
                                                    : (isStrongestShift
                                                        ? (shiftWarning
                                                            ? shiftWarning.color
                                                            : inspectionShiftDeltaColor(modelData.deltaFromCurrent))
                                                        : modelData.color))
                                                implicitWidth: isComparingToCurrent ? 124 : 108
                                                implicitHeight: isComparingToCurrent ? 96 : 78

                                                Column {
                                                    anchors.centerIn: parent
                                                    spacing: parent.parent.isComparingToCurrent ? 4 : 6

                                                    Label {
                                                        text: modelData.label
                                                        font.bold: true
                                                        horizontalAlignment: Text.AlignHCenter
                                                    }

                                                    Label {
                                                        visible: parent.parent.matchesAlertFocus || parent.parent.isOutlier || parent.parent.isStrongestShift
                                                        text: parent.parent.matchesAlertFocus
                                                            ? (parent.parent.alertFocus.source + " focus")
                                                            : (parent.parent.isOutlier
                                                            ? (parent.parent.outlierWarning && parent.parent.outlierWarning.level === "high"
                                                                ? "Alert"
                                                                : (parent.parent.outlierWarning && parent.parent.outlierWarning.level === "watch"
                                                                    ? "Watch"
                                                                    : "Outlier"))
                                                            : (parent.parent.shiftWarning && parent.parent.shiftWarning.level !== "normal"
                                                                ? "Review"
                                                                : "Shift"))
                                                        font.pixelSize: 10
                                                        font.bold: true
                                                        color: parent.parent.matchesAlertFocus
                                                            ? parent.parent.alertFocus.color
                                                            : (parent.parent.isOutlier
                                                            ? (parent.parent.outlierWarning
                                                                ? anomalySeverityColor(parent.parent.outlierWarning.level)
                                                                : (backend.darkTheme ? "#f8fafc" : "#1d4ed8"))
                                                            : (parent.parent.shiftWarning
                                                                ? parent.parent.shiftWarning.color
                                                                : inspectionShiftDeltaColor(modelData.deltaFromCurrent)))
                                                        horizontalAlignment: Text.AlignHCenter
                                                    }

                                                    Rectangle {
                                                        anchors.horizontalCenter: parent.horizontalCenter
                                                        width: 28
                                                        height: 4
                                                        radius: 2
                                                        color: modelData.color
                                                    }

                                                    Label {
                                                        text: Number(modelData.value).toFixed(2)
                                                        font.pixelSize: 16
                                                        horizontalAlignment: Text.AlignHCenter
                                                    }

                                                    Label {
                                                        visible: parent.parent.isComparingToCurrent
                                                        text: signedAxisValueLabel(modelData.deltaFromCurrent, Math.abs(Number(modelData.deltaFromCurrent)))
                                                            + " vs current"
                                                        font.pixelSize: 10
                                                        font.bold: true
                                                        color: inspectionShiftDeltaColor(modelData.deltaFromCurrent)
                                                        horizontalAlignment: Text.AlignHCenter
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                Label {
                                    visible: displayedValueEntries().length === 0
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: activeChannelCount() > 0
                                        ? "No visible channels selected."
                                        : currentDisplayEmptyText()
                                    opacity: 0.78
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }
                }
            }
        }

        Pane {
            padding: 24

            ColumnLayout {
                anchors.fill: parent
                spacing: 16

                Label {
                    text: "Settings snapshot"
                    font.pixelSize: 28
                    font.bold: true
                }

                Rectangle {
                    Layout.fillWidth: true
                    radius: 6
                    color: backend.darkTheme ? "#111827" : "#f3f4f6"
                    implicitHeight: 318

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12

                        Label { text: "Storage root"; font.bold: true }
                        Label {
                            Layout.fillWidth: true
                            text: backend.storageRootDirectory
                            wrapMode: Text.WrapAnywhere
                        }

                        Label { text: "CSV directory"; font.bold: true }
                        Label {
                            Layout.fillWidth: true
                            text: backend.csvDirectory
                            wrapMode: Text.WrapAnywhere
                        }

                        Label { text: "Image directory"; font.bold: true }
                        Label {
                            Layout.fillWidth: true
                            text: backend.imageDirectory
                            wrapMode: Text.WrapAnywhere
                        }

                        RowLayout {
                            spacing: 12

                            Button {
                                text: "Reload"
                                onClicked: backend.reload()
                            }

                            Button {
                                text: "Check directories"
                                onClicked: backend.ensureDirectories()
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            text: backend.storageStatusText
                            color: backend.storageReady ? "#16a34a" : (backend.darkTheme ? "#f59e0b" : "#b45309")
                            wrapMode: Text.WordWrap
                        }

                        Label {
                            Layout.fillWidth: true
                            visible: backend.lastError.length > 0 && backend.lastError !== backend.storageStatusText
                            text: backend.lastError
                            color: "#dc2626"
                            wrapMode: Text.WordWrap
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    radius: 6
                    color: backend.darkTheme ? "#1f2937" : "#e5e7eb"
                    implicitHeight: 120

                    GridLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        columns: 2
                        columnSpacing: 20
                        rowSpacing: 10

                        Label { text: "Adaptive window"; font.bold: true }
                        Switch { checked: backend.startupAdaptiveWindowEnabled; enabled: false }

                        Label { text: "Auto calibration"; font.bold: true }
                        Switch { checked: backend.startupAutoCalibrationEnabled; enabled: false }

                        Label { text: "Startup filter"; font.bold: true }
                        Switch { checked: backend.startupFilterEnabled; enabled: false }
                    }
                }
            }
        }
    }
}
