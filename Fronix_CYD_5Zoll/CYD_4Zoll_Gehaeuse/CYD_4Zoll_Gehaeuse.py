import adsk.core, adsk.fusion, traceback

def run(context):
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface
        design = adsk.fusion.Design.cast(app.activeProduct)
        rootComp = design.rootComponent

        # =================================================================
        # 1. BENUTZERPARAMETER ANLEGEN (in cm für Fusion API! 1 cm = 10 mm)
        #    Nach dem Ausführen bequem unter "Ändern -> Parameter ändern"
        # =================================================================
        userParams = design.userParameters
        params_to_create = [
            ("Platine_B",   "108.5 mm", "Breite der CYD-Platine"),
            ("Platine_H",   "62.0 mm",  "Hoehe der CYD-Platine"),
            ("Glas_B",      "86.0 mm",  "Sichtbare Displaybreite"),
            ("Glas_H",      "56.5 mm",  "Sichtbare Displayhoehe"),
            ("Glas_OffsetX","0.0 mm",   "Display Versatz X"),
            ("Glas_OffsetY","0.0 mm",   "Display Versatz Y"),
            ("Wand",        "2.5 mm",   "Wandstaerke Gehaeuse"),
            ("Tiefe",       "20.0 mm",  "Innentiefe fuer Stecker"),
            ("Spiel",       "0.4 mm",   "Toleranz um die Platine"),
            ("Eckradius",   "4.0 mm",   "Aussenradius der Ecken"),
            ("USB_Breite",  "12.0 mm",  "Ausschnitt USB-Buchse Breite"),
            ("USB_Hoehe",   "7.0 mm",   "Ausschnitt USB-Buchse Hoehe"),
            ("Magnet_D",    "20.3 mm",  "Durchmesser Neodym-Magnet")
        ]

        for name, expr, comment in params_to_create:
            if not userParams.itemByName(name):
                valInput = adsk.core.ValueInput.createByString(expr)
                userParams.add(name, valInput, "mm", comment)

        # Werte in cm auslesen (Fusion rechnet intern in Zentimetern)
        pB = userParams.itemByName("Platine_B").value
        pH = userParams.itemByName("Platine_H").value
        gB = userParams.itemByName("Glas_B").value
        gH = userParams.itemByName("Glas_H").value
        gOX = userParams.itemByName("Glas_OffsetX").value
        gOY = userParams.itemByName("Glas_OffsetY").value
        wand = userParams.itemByName("Wand").value
        tiefe = userParams.itemByName("Tiefe").value
        spiel = userParams.itemByName("Spiel").value
        eckR = userParams.itemByName("Eckradius").value
        usbB = userParams.itemByName("USB_Breite").value
        usbH = userParams.itemByName("USB_Hoehe").value
        magD = userParams.itemByName("Magnet_D").value

        aussenB = pB + 2 * (wand + spiel)
        aussenH = pH + 2 * (wand + spiel)
        gesamtT = tiefe + wand

        sketches = rootComp.sketches
        extrudes = rootComp.features.extrudeFeatures
        fillets = rootComp.features.filletFeatures
        shells = rootComp.features.shellFeatures
        xyPlane = rootComp.xYConstructionPlane

        # =================================================================
        # 2. GEHÄUSEKORPUS (FRONTSCHALE) ERSTELLEN
        # =================================================================
        skBody = sketches.add(xyPlane)
        lines = skBody.sketchCurves.sketchLines
        p1 = adsk.core.Point3D.create(-aussenB / 2, -aussenH / 2, 0)
        p2 = adsk.core.Point3D.create(aussenB / 2, aussenH / 2, 0)
        lines.addCenterPointRectangle(adsk.core.Point3D.create(0, 0, 0), p2)

        profBody = skBody.profiles.item(0)
        extInput = extrudes.createInput(profBody, adsk.fusion.FeatureOperations.NewBodyFeatureOperation)
        extInput.setDistanceExtent(False, adsk.core.ValueInput.createByReal(gesamtT))
        bodyExt = extrudes.add(extInput)
        frontBody = bodyExt.bodies.item(0)
        frontBody.name = "CYD_Frontschale"

        # Vertikale Aussenkanten abrunden
        vertEdges = adsk.core.ObjectCollection.create()
        for edge in frontBody.edges:
            if abs(edge.startVertex.geometry.z - edge.endVertex.geometry.z) > 0.1:
                vertEdges.add(edge)
        if vertEdges.count > 0:
            filletInput = fillets.createInput()
            filletInput.addConstantRadiusEdgeSet(vertEdges, adsk.core.ValueInput.createByReal(eckR), True)
            fillets.add(filletInput)

        # Schale nach hinten aushoehlen (obere Flaeche bei Z = gesamtT oeffnen)
        topFace = None
        for face in frontBody.faces:
            if abs(face.centroid.z - gesamtT) < 0.001:
                topFace = face
                break
        if topFace:
            facesColl = adsk.core.ObjectCollection.create()
            facesColl.add(topFace)
            shellInput = shells.createInput(facesColl, False)
            shellInput.insideThickness = adsk.core.ValueInput.createByReal(wand)
            shells.add(shellInput)

        # =================================================================
        # 3. DISPLAY-FENSTER IN DIE FRONTWAND SCHNEIDEN
        # =================================================================
        skDisp = sketches.add(xyPlane)
        cDisp = adsk.core.Point3D.create(gOX, gOY, 0)
        pDisp = adsk.core.Point3D.create(gOX + gB / 2, gOY + gH / 2, 0)
        skDisp.sketchCurves.sketchLines.addCenterPointRectangle(cDisp, pDisp)

        profDisp = skDisp.profiles.item(0)
        cutDispInput = extrudes.createInput(profDisp, adsk.fusion.FeatureOperations.CutFeatureOperation)
        cutDispInput.setDistanceExtent(False, adsk.core.ValueInput.createByReal(wand + 0.1))
        extrudes.add(cutDispInput)

        # =================================================================
        # 4. SEITLICHER AUSSCHNITT FÜR USB-BUCHSE (LINKE SEITE)
        # =================================================================
        yzPlane = rootComp.yZConstructionPlane
        skUsb = sketches.add(yzPlane)
        # Achtung: In YZ-Skizze entspricht Skizzen-X der Welt-Y-Achse und Skizzen-Y der Welt-Z-Achse (negativ)
        zCenter = wand + 0.55 # 5.5 mm ueber Frontplatte
        cUsb = adsk.core.Point3D.create(0, -zCenter, 0)
        pUsb = adsk.core.Point3D.create(usbB / 2, -(zCenter + usbH / 2), 0)
        skUsb.sketchCurves.sketchLines.addCenterPointRectangle(cUsb, pUsb)

        profUsb = skUsb.profiles.item(0)
        cutUsbInput = extrudes.createInput(profUsb, adsk.fusion.FeatureOperations.CutFeatureOperation)
        cutUsbInput.setAllExtent(adsk.fusion.ExtentDirections.NegativeExtentDirection)
        extrudes.add(cutUsbInput)

        # =================================================================
        # 5. KABELDURCHFÜHRUNG UNTEN FÜR UART-KABEL (Ø 6.5 mm)
        # =================================================================
        xzPlane = rootComp.xZConstructionPlane
        skCable = sketches.add(xzPlane)
        cCable = adsk.core.Point3D.create(0, -(wand + 0.8), 0)
        skCable.sketchCurves.sketchCircles.addByCenterRadius(cCable, 0.325)

        profCable = skCable.profiles.item(0)
        cutCableInput = extrudes.createInput(profCable, adsk.fusion.FeatureOperations.CutFeatureOperation)
        cutCableInput.setAllExtent(adsk.fusion.ExtentDirections.PositiveExtentDirection)
        extrudes.add(cutCableInput)

        # =================================================================
        # 6. RÜCKDECKEL MIT KLEMMRAND & MAGNET-TASCHEN (NEBEN DER SCHALE)
        # =================================================================
        offsetX = aussenB + 1.5 # Deckel daneben platzieren
        skBack = sketches.add(xyPlane)
        cBack = adsk.core.Point3D.create(offsetX, 0, 0)
        pBack = adsk.core.Point3D.create(offsetX + aussenB / 2, aussenH / 2, 0)
        skBack.sketchCurves.sketchLines.addCenterPointRectangle(cBack, pBack)

        profBack = skBack.profiles.item(0)
        backExtInput = extrudes.createInput(profBack, adsk.fusion.FeatureOperations.NewBodyFeatureOperation)
        backExtInput.setDistanceExtent(False, adsk.core.ValueInput.createByReal(wand))
        backExt = extrudes.add(backExtInput)
        backBody = backExt.bodies.item(0)
        backBody.name = "CYD_Rueckdeckel"

        # Aussenkanten Deckel abrunden
        backVertEdges = adsk.core.ObjectCollection.create()
        for edge in backBody.edges:
            if abs(edge.startVertex.geometry.z - edge.endVertex.geometry.z) > 0.1:
                backVertEdges.add(edge)
        if backVertEdges.count > 0:
            fBackInput = fillets.createInput()
            fBackInput.addConstantRadiusEdgeSet(backVertEdges, adsk.core.ValueInput.createByReal(eckR), True)
            fillets.add(fBackInput)

        # Steck-Rand (Lippe) auf der Innenseite des Deckels
        skLip = sketches.add(xyPlane)
        lipB = pB + 2 * spiel - 0.03 # 0.3 mm Klemmsitz
        lipH = pH + 2 * spiel - 0.03
        pLip = adsk.core.Point3D.create(offsetX + lipB / 2, lipH / 2, 0)
        skLip.sketchCurves.sketchLines.addCenterPointRectangle(cBack, pLip)

        profLip = skLip.profiles.item(0)
        lipExtInput = extrudes.createInput(profLip, adsk.fusion.FeatureOperations.JoinFeatureOperation)
        lipExtInput.setDistanceExtent(False, adsk.core.ValueInput.createByReal(wand + 0.35))
        extrudes.add(lipExtInput)

        # 2 Taschen fuer Neodym-Magnete (2.0 mm tief) auf der Rueckseite
        skMag = sketches.add(xyPlane)
        for mx in [-2.8, 2.8]:
            cMag = adsk.core.Point3D.create(offsetX + mx, 0, 0)
            skMag.sketchCurves.sketchCircles.addByCenterRadius(cMag, magD / 2)

        for i in range(skMag.profiles.count):
            profMag = skMag.profiles.item(i)
            magCut = extrudes.createInput(profMag, adsk.fusion.FeatureOperations.CutFeatureOperation)
            magCut.setDistanceExtent(False, adsk.core.ValueInput.createByReal(0.20))
            extrudes.add(magCut)

        ui.messageBox("Gehaeuse erfolgreich erstellt!\n\nDu kannst alle Masse unter 'Aendern -> Parameter aendern' anpassen.")

    except:
        if ui:
              ui.messageBox('Fehler beim Ausfuehren:\n{}'.format(traceback.format_exc()))