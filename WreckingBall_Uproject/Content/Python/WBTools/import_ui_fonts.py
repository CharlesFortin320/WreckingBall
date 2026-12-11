"""Import the hub UI fonts (Lilita One, Nunito) as Font Faces and build composite Fonts.
Source TTFs: Content/Art/UI/Fonts/Source (OFL licence files next to them).
Devis : claude/devis-main-menu-hub.md, lot F.
"""
import os
import unreal

SRC = os.path.join(unreal.Paths.project_content_dir(), 'Art/UI/Fonts/Source')
DST = '/Game/Art/UI/Fonts'
FACES = [
    ('LilitaOne-Regular.ttf', 'FF_LilitaOne_Regular'),
    ('Nunito-Regular.ttf', 'FF_Nunito_Regular'),
    ('Nunito-SemiBold.ttf', 'FF_Nunito_SemiBold'),
    ('Nunito-ExtraBold.ttf', 'FF_Nunito_ExtraBold'),
]
log = unreal.log
atools = unreal.AssetToolsHelpers.get_asset_tools()

faces = {}
for file_name, asset_name in FACES:
    path = '%s/%s' % (DST, asset_name)
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.filename = os.path.join(SRC, file_name)
        task.destination_path = DST
        task.destination_name = asset_name
        task.automated = True
        task.replace_existing = True
        task.save = True
        if hasattr(unreal, 'FontFaceFactory'):
            task.factory = unreal.FontFaceFactory()
        atools.import_asset_tasks([task])
        for p in task.imported_object_paths:
            log('[WBFonts] imported %s' % p)
    faces[asset_name] = unreal.load_asset(path)
    log('[WBFonts] face %s -> %s' % (path, type(faces[asset_name]).__name__))

for name, face in faces.items():
    if isinstance(face, unreal.FontFace):
        try:
            face.set_editor_property('loading_policy', unreal.FontLoadingPolicy.INLINE)
        except Exception as e:
            unreal.log_warning('[WBFonts] loading policy: %s' % e)
        unreal.EditorAssetLibrary.save_loaded_asset(face)

def make_font(asset_name, entries):
    path = '%s/%s' % (DST, asset_name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        font = unreal.load_asset(path)
    else:
        font = atools.create_asset(asset_name, DST, unreal.Font, unreal.FontFactory())
    font.set_editor_property('font_cache_type', unreal.FontCacheType.RUNTIME)
    tf_entries = []
    for entry_name, face_name in entries:
        e = unreal.TypefaceEntry()
        e.set_editor_property('name', entry_name)
        fd = unreal.FontData()
        fd.set_editor_property('font_face_asset', faces[face_name])
        e.set_editor_property('font', fd)
        tf_entries.append(e)
    typeface = unreal.Typeface()
    typeface.set_editor_property('fonts', tf_entries)
    comp = font.get_editor_property('composite_font')
    comp.set_editor_property('default_typeface', typeface)
    font.set_editor_property('composite_font', comp)
    unreal.EditorAssetLibrary.save_loaded_asset(font)
    log('[WBFonts] font %s with %d typefaces' % (path, len(tf_entries)))

try:
    make_font('Font_UI_Display', [('Regular', 'FF_LilitaOne_Regular')])
    make_font('Font_UI_Body', [('Regular', 'FF_Nunito_Regular'), ('SemiBold', 'FF_Nunito_SemiBold'), ('ExtraBold', 'FF_Nunito_ExtraBold')])
except Exception as e:
    unreal.log_error('[WBFonts] composite font failed: %s' % e)
log('[WBFonts] done')
