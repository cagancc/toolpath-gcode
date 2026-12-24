import csv
import os
import traceback
import adsk.core
import adsk.fusion


def run(context):
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface
        design = adsk.fusion.Design.cast(app.activeProduct)

        if not design:
            ui.messageBox("Open an active Design document first.")
            return

        sketch = adsk.fusion.Sketch.cast(app.activeDocument.products.itemByProductType("DesignProductType").activeEditObject)
        if not sketch:
            sketches = design.rootComponent.sketches
            if sketches.count == 0:
                ui.messageBox("No sketch found in the active design.")
                return
            sketch = sketches.item(sketches.count - 1)

        points_mm = []
        for line in sketch.sketchCurves.sketchLines:
            sp = line.startSketchPoint.geometry
            ep = line.endSketchPoint.geometry
            points_mm.append((sp.x * 10.0, sp.y * 10.0))
            points_mm.append((ep.x * 10.0, ep.y * 10.0))

        if not points_mm:
            ui.messageBox("Selected sketch has no line geometry.")
            return

        xs = [p[0] for p in points_mm]
        ys = [p[1] for p in points_mm]
        width = max(xs) - min(xs)
        height = max(ys) - min(ys)

        out_path = os.path.join(os.path.expanduser("~"), "sketch_points.csv")
        with open(out_path, "w", newline="", encoding="utf-8") as f:
            writer = csv.writer(f)
            writer.writerow(["x_mm", "y_mm"])
            for x, y in points_mm:
                writer.writerow([round(x, 3), round(y, 3)])

        cmd = (
            f".\\toolpath.exe {width:.1f} {height:.1f} "
            f"6 2.5 2 600 zigzag.nc 1 zigzag"
        )
        ui.messageBox(
            f"Exported {len(points_mm)} points to:\n{out_path}\n\n"
            f"Detected bounds: {width:.2f} x {height:.2f} mm\n\n"
            f"CLI command:\n{cmd}"
        )

    except Exception:
        if ui:
            ui.messageBox("Error:\n" + traceback.format_exc())