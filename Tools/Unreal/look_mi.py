"""Print the settings of a material instance. Usage: Tools/ue_python.sh "Tools/Unreal/look_mi.py /Game/path/MI_Name" """
import sys, unreal; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
for p in sys.argv[1:]:
    i = EAL.load_asset(p); log(p, 'parent', i.parent.get_name(), 'base', i.get_base_material().get_path_name())
    for v in i.vector_parameter_values: c = v.parameter_value; log(' V', v.parameter_info.name, [round(x, 3) for x in (c.r, c.g, c.b, c.a)])
    for v in i.scalar_parameter_values: log(' S', v.parameter_info.name, round(v.parameter_value, 3))
    for v in i.texture_parameter_values: log(' T', v.parameter_info.name, v.parameter_value.get_name() if v.parameter_value else None)
