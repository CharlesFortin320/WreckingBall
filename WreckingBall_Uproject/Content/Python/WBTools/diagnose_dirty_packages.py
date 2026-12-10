"""Diagnoses the "Save Content" prompt: lists the packages the editor thinks are modified, then turns on the native
Package.DumpStackTraceOnDirty trace, so every package marked dirty from now on logs the call stack that dirtied it
(LogObj warning "***** Package ... Marked Dirty ******" in the Output Log)."""
import unreal

content = unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
maps = unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
unreal.log_warning("WB dirty packages: {} content, {} map(s).".format(len(content), len(maps)))
for package in list(content) + list(maps):
    unreal.log_warning("WB dirty package: {}".format(package.get_path_name()))

unreal.SystemLibrary.execute_console_command(None, "Package.DumpStackTraceOnDirty -1")
unreal.log_warning("WB dirty packages: Package.DumpStackTraceOnDirty is on (every new dirty package logs its call stack).")
