import nuke

if (nuke.NUKE_VERSION_MAJOR, nuke.NUKE_VERSION_MINOR) in ((15, 1), (16, 0), (17, 0), (17, 1)):
    nuke.menu("Nodes").addCommand("Filter/oidnDenoise", lambda: nuke.createNode("oidnDenoise"), icon="oidnDenoise.png")
