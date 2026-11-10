"""Run only in an AshFarmFixTest_* copy; never saves project assets.

Launch the editor with -ExecCmds="py <absolute path to this script>".
Adds/replaces reflected PlantBed/HandPump properties and functions, then removes them.
Checks CDOs and existing level actors after every successful Live Coding patch.
"""
import json
import re
import time
from pathlib import Path

import unreal

root = Path(unreal.Paths.project_dir()).resolve()
if not root.name.startswith("AshFarmFixTest_"):
    raise RuntimeError("Regression script requires an isolated AshFarmFixTest_* project")

headers = {name: root / ("Source/AshFarm/Public/Actors/" + name + ".h")
           for name in ("PlantBed", "HandPump")}
baselines = {name: path.read_text(encoding="utf-8-sig") for name, path in headers.items()}
output = root / "Saved/ArchetypeFixRegression"
output.mkdir(parents=True, exist_ok=True)
for name, text in baselines.items():
    (output / (name + ".h.original")).write_text(text, encoding="utf-8")
log_path = root / "Saved/Logs/AshFarm.log"
state = {"phase": "start", "round": 0, "next": time.monotonic() + 5, "checks": []}


def command(text):
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    unreal.SystemLibrary.execute_console_command(world, text)


def finish(passed, reason):
    for name, path in headers.items():
        path.write_text(baselines[name], encoding="utf-8")
    state["phase"] = "done"
    state["passed"] = passed
    state["reason"] = reason
    report = {key: value for key, value in state.items() if key != "handle"}
    (output / "result.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    unreal.log("LC_REGRESSION_" + ("PASS " if passed else "FAIL ") + reason)
    unreal.unregister_slate_post_tick_callback(state["handle"])
    command("AshFarm.LiveCodingFix.Status")
    command("QUIT_EDITOR")


def begin_round():
    state["round"] += 1
    number = state["round"]
    for name, path in headers.items():
        text = baselines[name]
        if number <= 3:
            field = ("\n    UPROPERTY(VisibleAnywhere, Category = \"Regression\")\n"
                     "    int32 ArchetypeRegressionProbe%d = %d;\n"
                     "    UFUNCTION(BlueprintCallable, Category = \"Regression\")\n"
                     "    int32 ArchetypeRegressionFunction%d() const { return %d; }\n"
                     % (number, 100 + number, number, 100 + number))
            marker = "A" + name + "();"
            assert marker in text
            text = text.replace(marker, marker + field, 1)
        path.write_text(text, encoding="utf-8")
    state["offset"] = len(log_path.read_text(encoding="utf-8", errors="replace"))
    state["deadline"] = time.monotonic() + 240
    state["phase"] = "compiling"
    unreal.log("LC_REGRESSION_BEGIN round=" + str(number))
    command("LiveCoding.Compile")


def tick(delta):
    now = time.monotonic()
    if now < state["next"] or state["phase"] == "done":
        return
    state["next"] = now + 1
    try:
        if state["phase"] == "start":
            text = log_path.read_text(encoding="utf-8", errors="replace")
            assert "LC_ARCHETYPE_FIX status=installed" in text
            assert "LC_REFLECTION_CYCLE_GUARD status=installed" in text
            command("AshFarm.LiveCodingFix.SelfTest")
            assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/0_/Maps/Main')
            begin_round()
        elif state["phase"] == "compiling":
            text = log_path.read_text(encoding="utf-8", errors="replace")[state["offset"]:]
            if "Live coding succeeded" in text:
                state["phase"] = "verify"
                state["next"] = now + 3
            elif "Failed to link patch" in text or "Compilation failed" in text:
                finish(False, "Live Coding compile/link failed")
            elif now > state["deadline"]:
                finish(False, "Live Coding did not complete within 240 seconds")
        elif state["phase"] == "verify":
            number = state["round"]
            actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
            checked = {}
            for name in headers:
                native = unreal.load_class(None, '/Script/AshFarm.' + name)
                bp = unreal.load_asset('/Game/0_/BPs/BP_' + name)
                unreal.BlueprintEditorLibrary.compile_blueprint(bp)
                instances = [actor for actor in actors if isinstance(actor, getattr(unreal, name))]
                assert instances, name
                if number <= 3:
                    field = "ArchetypeRegressionProbe" + str(number)
                    for obj in [unreal.get_default_object(native), unreal.get_default_object(bp.generated_class())] + instances:
                        assert obj.get_editor_property(field) == 100 + number, obj.get_name()
                        assert obj.call_method("ArchetypeRegressionFunction" + str(number)) == 100 + number, obj.get_name()
                checked[name] = len(instances)
            command("AshFarm.LiveCodingFix.Status")
            state["checks"].append({"round": number, "instances": checked})
            unreal.log("LC_REGRESSION_VERIFIED round=" + str(number))
            if number < 4:
                begin_round()
            else:
                text = log_path.read_text(encoding="utf-8", errors="replace")
                counts = re.findall(r"snapshot_calls=(\d+)", text)
                assert counts and max(map(int, counts)) > 0, "Protected engine call site was never exercised"
                assert "LC_ARCHETYPE_FIX_SELFTEST PASS" in text
                assert "LC_REFLECTION_CYCLE_SELFTEST PASS" in text
                finish(True, "Four reflected-member reloads across PlantBed and HandPump completed")
    except Exception as error:
        finish(False, repr(error))


state["handle"] = unreal.register_slate_post_tick_callback(tick)
unreal.log("LC_REGRESSION_SCHEDULED")
