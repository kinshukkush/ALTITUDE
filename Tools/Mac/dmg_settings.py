# How the Mac installer window looks. Read by dmgbuild; started from Tools/dmg.sh.
import os
R = os.environ['ALT_ROOT']; format = os.environ.get('ALT_FORMAT', 'ULFO'); filesystem = 'APFS' if format == 'ULFO' else 'HFS+'
files = [(os.environ['ALT_APP'], 'ALTITUDE.app')]; symlinks = {'Applications': '/Applications'} # hiding the .app ending would tag the signed app and break its signature
background = R + '/ArtSource/Icon/dmg.png'; window_rect = ((240, 180), (660, 420)); default_view = 'icon-view'; show_status_bar = show_tab_view = show_toolbar = show_pathbar = show_sidebar = False
icon_size = 128; text_size = 13; icon_locations = {'ALTITUDE.app': (170, 220), 'Applications': (490, 220)}
# dmgbuild sizes the image tightly and does not notice when the copy runs out of room, which once left a library out. Spare space costs nothing after compression.
size = f"{sum(os.lstat(os.path.join(r, f)).st_size for r, _, fs in os.walk(os.environ['ALT_APP']) for f in fs)//1024+800000}K"
