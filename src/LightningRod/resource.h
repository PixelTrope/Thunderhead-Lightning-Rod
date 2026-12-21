#pragma once

#define IDI_LR_APP              1     // the icon Explorer shows
#define IDR_LR_MENU             101
#define IDD_LR_SETTINGS         102

#define IDM_LR_EXIT             1001
#define IDM_LR_SETTINGS         1101
#define IDM_LR_VIEW_LOG         1102
#define IDM_LR_UTILITIES        1201  // Node Control > Utilities (a button that opens its nested commands)
#define IDM_LR_START_DELUGE     1202
#define IDM_LR_ABOUT            1301

// Settings dialog
#define IDC_RELAY_CHECK         2001  // Act as SMB1 Relay
#define IDC_RELAY_IP            2002  // the Windows XP client relayed to
#define IDC_RELAY_INFO          2003
#define IDC_RENDERHOST_LABEL    2004  // "Bryce 3D Network Render Host (B3NDHR) mode"
#define IDC_RENDERHOST_SWITCH   2005  // the two-position slider (owner-drawn button)
#define IDC_RENDERHOST_STATE    2006  // "Off" / "On" beside it
#define IDC_RENDERBIN_LABEL     2007  // "RENDER.BIN folder"
#define IDC_RENDERBIN_PATH      2008  // where the host writes the frames
#define IDC_RENDERBIN_NOTE      2009  // exists / is created note
#define IDC_NET_INFO            2010  // the networks explanation
#define IDC_NET_LIST            2011  // every adapter with a working address; checked = announced on
#define IDC_NET_PREFERRED       2012  // the preferred adapter (combo box; first entry = automatic)
#define IDC_HOSTS_INFO          2013  // the preferred hosts explanation
#define IDC_HOSTS               2014  // preferred Thunderhead hosts, one per line, first tried first
