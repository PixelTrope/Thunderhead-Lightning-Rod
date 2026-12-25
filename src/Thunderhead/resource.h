#pragma once

#define IDI_APP                 1     // first icon = the one Explorer shows
#define IDR_MENU                101
#define IDD_INTERVAL            103
#define IDD_RENAME              104
#define IDD_BATCH               105
#define IDD_TEXTBOX             106
#define IDD_SOUND               107
#define IDD_RELAY               108
#define IDD_MESSAGE             109
#define IDD_RENDERJOB           110
#define IDD_RENDERBIN           111
#define IDD_SHARE               112
#define IDD_ADDCLIENT           113
#define IDD_EDITFLAGS           114

#define IDM_FILE_EXIT           1001
#define IDM_HELP_ABOUT          1301

#define IDC_INTERVAL_COMBO      2101
#define IDC_DARK_SWITCH         2102   // the Dark Mode two-position slider (owner-drawn button)
#define IDC_DARK_STATE          2103   // "Off" / "On" beside it
#define IDC_TH_AUDIO_SWITCH     2104   // Thunderhead Audio slider
#define IDC_TH_AUDIO_STATE      2105
#define IDC_LR_AUDIO_SWITCH     2106   // All Lightning Rods Audio slider
#define IDC_LR_AUDIO_STATE      2107

// static pane
#define IDC_STATIC_TITLE        2201
#define IDC_FLAG_WOL            2202
#define IDC_FLAG_BOOT           2203
#define IDC_FLAG_AUTOLOGIN      2204
#define IDC_FLAG_AUTOROD        2205
#define IDC_FLAG_AUTOLIGHTNING  2206
#define IDC_STATIC_LIST         2207
#define IDC_FLAG_HEADER         2208   // "Info Flags (does not change any setting or function)"
#define IDC_BOOT_ALARM          2209   // time-of-day picker beside Boot on Alarm
#define IDC_FLAG_RENDERHOST     2210   // "Bryce 3D Network Render Host (B3NDHR)"

// command pane buttons
#define IDC_CMD_FIRST           3000
#define IDC_CMD_RUN_LIGHTNING   3000
#define IDC_CMD_STOP            3001
#define IDC_CMD_PING            3002
#define IDC_CMD_RESTART_LR      3003
#define IDC_CMD_EXIT_LR         3004
#define IDC_CMD_CHECK_ALL       3005
#define IDC_CMD_CHECK_NONE      3006
#define IDC_CMD_SHUTDOWN_NODE   3010
#define IDC_CMD_START_TV        3011
#define IDC_CMD_MESSAGE         3012
#define IDC_CMD_SOUND           3013
#define IDC_CMD_BATCH           3014
#define IDC_CMD_WOL             3015
#define IDC_CMD_UPDATE          3017
#define IDC_CMD_RENAME          3018
#define IDC_CMD_OPEN_SHARE      3019
#define IDC_CMD_COPY            3020
#define IDC_CMD_PRIORITY        3021
#define IDC_CMD_ABORT_SHUTDOWN  3022
#define IDC_CMD_VIEW_LOCAL_LOG  3023
#define IDC_CMD_VIEW_REMOTE_LOG 3024
#define IDC_CMD_SET_TIME        3025
#define IDC_CMD_NETPING         3026
#define IDC_CMD_MUTE            3027
#define IDC_CMD_UNMUTE          3028
#define IDC_CMD_REMOVE_OFFLINE  3029
#define IDC_CMD_SETTINGS        3031
#define IDC_CMD_SET_RELAY       3032
#define IDC_CMD_TOGGLE_RENDERHOST 3033
#define IDC_CMD_BRYCE_START     3034
#define IDC_CMD_BRYCE_STOP      3035
#define IDC_CMD_RENDER_JOB      3036
#define IDC_CMD_INVERT          3037
#define IDC_CMD_SELECT_GROUP    3038
#define IDC_CMD_SEL_OFFLINE     3039
#define IDC_CMD_SEL_UNAUTH      3040
#define IDC_CMD_SEL_OUTDATED    3041
#define IDC_CMD_SEL_RELAY       3042
#define IDC_CMD_SEL_HOST        3043
#define IDC_CMD_COMMAND_FILE    3044
#define IDC_CMD_UTILITIES       3045
#define IDC_CMD_CONFIGURE       3046
#define IDC_CMD_BRYCE3D         3047
#define IDC_CMD_ADD_CLIENT      3048
#define IDC_CMD_EDIT_FLAGS      3049
#define IDC_CMD_RESTART_LR_NOW  3050   // nested under Restart LR
#define IDC_CMD_RESTART_LR_ELEVATED 3051
#define IDC_CMD_LAST            3051

// rename dialog
#define IDC_RENAME_INFO         2301
#define IDC_RENAME_NAME         2302
#define IDC_RENAME_REBOOT       2303

// remote batch file dialog
#define IDC_BATCH_INFO          2401
#define IDC_BATCH_TEXT          2402
#define IDC_BATCH_BROWSE        2403
#define IDC_BATCH_EXECUTE       2404
#define IDC_BATCH_MAXIMIZED     2405
#define IDC_BATCH_FRONT         2406
#define IDC_BATCH_KIND_BAT      2407   // File type radios, contiguous: bat, ps1, exe
#define IDC_BATCH_KIND_PS1      2408
#define IDC_BATCH_KIND_EXE      2409
#define IDC_BATCH_EXE_LABEL     2410
#define IDC_BATCH_EXE           2411   // the executable's name or relative path in the client's shared folder

// text display box
#define IDC_TEXTBOX_TEXT        2601

// Play Sound dialog
#define IDC_SOUND_INFO          2701
#define IDC_SOUND_LIST          2702
#define IDC_SOUND_PLAY_HERE     2703
#define IDC_SOUND_PLAY_CLIENTS  2704

// Set Relay Address dialog
#define IDC_RELAY_INFO          2901
#define IDC_RELAY_SWITCH        2902   // Relay On/Off slider (owner-drawn button)
#define IDC_RELAY_STATE         2903
#define IDC_RELAY_DEST          2904

// Display Message dialog
#define IDC_MSG_INFO            3101
#define IDC_MSG_TEXT            3102
#define IDC_MSG_TIMED_SWITCH    3103   // Until Dismissed / Timed slider (owner-drawn button)
#define IDC_MSG_TIMED_STATE     3104
#define IDC_MSG_SECONDS         3105
#define IDC_MSG_RADIO_FIRST     3110   // one radio per sound category, in kSoundCategories order, then Silent message

// RENDER.BIN dialog, shown when a client is toggled to Bryce 3D Network Render Host
#define IDC_RBIN_INFO           3301
#define IDC_RBIN_PATH           3302

// Create Remote Shared Folder dialog (from Copy Files or Folder to Client)
#define IDC_SHARE_INFO          3401
#define IDC_SHARE_PATH          3402   // the folder on the client, a full local path
#define IDC_SHARE_NAME          3403   // the share name

// Add Client at Address dialog
#define IDC_ADD_INFO            3501
#define IDC_ADD_HOST            3502   // the client's computer name or IPv4 address

// Render Job on Host dialog
#define IDC_JOB_INFO            3201
#define IDC_JOB_HOST            3202   // the online render hosts
#define IDC_JOB_SCENE           3203
#define IDC_JOB_SCENE_BROWSE    3204
#define IDC_JOB_TEXTURES        3205
#define IDC_JOB_TEXTURES_BROWSE 3206
#define IDC_JOB_OUTPUT          3207
#define IDC_JOB_FIRST           3208
#define IDC_JOB_LAST            3209
#define IDC_JOB_GEN3            3210   // which Bryce opens the scene: 7 and 7 Pro, 6.x, 5.x (contiguous radios)
#define IDC_JOB_GEN2            3211
#define IDC_JOB_GEN1            3212
#define IDC_JOB_MODE_COPY       3213   // scene source: copy from here
#define IDC_JOB_MODE_EXISTING   3214   // scene source: a file already in the host's jobs folder

// Settings dialog, sound scheme section
#define IDC_SCHEME_DEFAULT      2801
#define IDC_SCHEME_CUSTOM       2802
#define IDC_SCHEME_INFO         2803
#define IDC_SCHEME_LIST         2804
#define IDC_SCHEME_BROWSE       2805
#define IDC_SCHEME_RESET        2806
#define IDC_SCHEME_PLAY         2807

// Edit Info Flags dialog (one per checked client)
#define IDC_EF_INFO             3601
#define IDC_EF_GROUP            3602   // combo box: the client's group, with every group in use to pick from
#define IDC_EF_COMMENT          3603
#define IDC_EF_WOL              3604
#define IDC_EF_BOOT             3605
#define IDC_EF_ALARM            3606   // Boot on Alarm time picker; its own check box clear = no time set
#define IDC_EF_AUTOLOGIN        3607
#define IDC_EF_AUTOROD          3608
#define IDC_EF_AUTOLIGHTNING    3609
#define IDC_EF_RENDERHOST       3610
#define IDC_EF_AUTOSHUTDOWN     3611
