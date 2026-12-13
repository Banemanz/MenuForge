"""Public-reference catalog. Not verified against the user's Hoodlum IDB."""
PAGES = '''STATS START_GAME BRIEF AUDIO_SETTINGS DISPLAY_SETTINGS MAP NEW_GAME_ASK SELECT_GAME MISSION_PACK_LOADING_ASK LOAD_GAME DELETE_GAME LOAD_GAME_ASK DELETE_GAME_ASK LOAD_FIRST_SAVE DELETE_FINISHED DELETE_SUCCESSFUL GAME_SAVE SAVE_WRITE_ASK SAVE_DONE_1 SAVE_DONE_2 GAME_SAVED GAME_LOADED GAME_WARNING_DONT_SAVE ASK_DISPLAY_DEFAULT_SETS ASK_AUDIO_DEFAULT_SETS CONTROLS_RESET USER_TRACKS_OPTIONS DISPLAY_ADVANCED LANGUAGE SAVE_GAME_DONE SAVE_GAME_FAILED SAVE_WRITE_FAILED SAVE_FAILED_FILE_ERROR OPTIONS MAIN_MENU QUIT_GAME_ASK CONTROLLER_SETUP REDEFINE_CONTROLS CONTROLS_DEFINITION MOUSE_SETTINGS JOYPAD_SETTINGS PAUSE_MENU INITIAL EMPTY'''.split()
ACTIONS = '''NA TEXT BACK YES NO MENU USER_TRACKS_SCAN CTRLS_JOYPAD CTRLS_FOOT CTRLS_CAR NEW_GAME MPACK MPACKGAME SAVE_SLOT STANDARD_GAME 15 16 17 SAVE_GAME 19 SKIP STAT INVERT_PAD 23 FRAME_LIMITER SUBTITLES WIDESCREEN BRIGHTNESS RADIO_VOL SFX_VOL RADIO_EQ RADIO_RETUNE RADIO_STATION SHOW_LEGEND RADAR_MODE HUD_MODE LANGUAGE LANG_ENGLISH LANG_FRENCH LANG_GERMAN LANG_ITALIAN LANG_SPANISH FX_QUALITY MIP_MAPPING ANTIALIASING 45 CONTROLS_MOUSE_INVERT_Y CONTROLS_JOY_INVERT_X CONTROLS_JOY_INVERT_Y CONTROLS_JOY_INVERT_X2 CONTROLS_JOY_INVERT_Y2 CONTROLS_JOY_SWAP_AXIS1 CONTROLS_JOY_SWAP_AXIS2 QUIT MENU_CLOSE PAUSE RESOLUTION RESET_CFG CONTROL_TYPE MOUSE_STEERING MOUSE_FLY DRAW_DIST MOUSE_SENS USER_TRACKS_PLAY_MODE USER_TRACKS_AUTO_SCAN STORE_PHOTOS'''.split()
SPRITES = '''ARROW PLAYBACK KROSE KDST BOUNCE SFUR RLS RADIOX CSR KJAH MASTER_SOUNDS WCTR TPLAYER BACK2 BACK3 BACK4 BACK5 BACK6 BACK7 BACK8 MAP BACK8_TOP BACK8_RIGHT MOUSE CROSS_HAIR'''.split()
# gta-reversed CMenuManager::InjectHooks; names follow this source.
FUNCTIONS = '''574350 Constructor lifecycle
579440 Destructor lifecycle
5744D0 Initialise lifecycle
572EC0 LoadAllTextures assets
5730A0 SwapTexturesRound assets
574630 UnloadTextures assets
573260 InitialiseChangedLanguageSettings localization
573CD0 HasLanguageChanged localization
573330 DoSettingsBeforeStartingAGame lifecycle
5733E0 StretchX layout
573410 StretchY layout
573680 SwitchToNewScreen navigation
573A00 ScrollRadioStations audio
573A60 SetFrontEndRenderStates render
573AE0 SetDefaultPreferences settings
573E70 GetNumberOfMenuOptions navigation
576AE0 JumpToGenericMessageScreen navigation
57C290 DrawFrontEnd render
57B750 DrawBackground render
5794A0 DrawStandardMenus render
573EE0 DrawWindow render
578F50 DrawWindowedText render
57D860 DrawQuitGameScreen render
57D8D0 DrawControllerScreenExtraText render
57E6E0 DrawControllerBound render
57F300 DrawControllerSetupScreen render
57C520 CentreMousePointer input
57C8F0 LoadSettings settings
57C660 SaveSettings settings
57DDE0 SaveStatsToFile stats
57C490 SaveLoadFileError_SetUpErrorScreen saves
573440 CheckSliderMovement input
573840 CheckFrontEndUpInput input
5738B0 CheckFrontEndDownInput input
573920 CheckFrontEndLeftInput input
573990 CheckFrontEndRightInput input
576B70 CheckForMenuClosing lifecycle
57C4F0 CheckHover input
57D720 CheckMissionPackValidMenu saves
57DB20 CheckCodesForControls input
576860 DisplaySlider render
57E240 DisplayHelperText render
57CD10 SetHelperText render
57CD30 ResetHelperText render
579330 MessageScreen render
574010 SmallMessageScreen render
575130 PrintMap map
574900 PrintStats stats
576320 PrintBriefs briefs
5746F0 PrintRadioStationList audio
57FD70 UserInput input
5773D0 AdditionalOptionInput input
57E4D0 CheckRedefineControlInput input
57EF50 RedefineScreenUserInput input
57B440 Process lifecycle
573CF0 ProcessStreaming streaming
578D60 ProcessFileActions saves
57B480 ProcessUserInput input
576FE0 ProcessMenuOptions actions
57CD50 ProcessPCMenuOptions actions
57D520 ProcessMissionPackNewGame saves'''
FUNCS = [(int(a,16), 'CMenuManager::'+n, c) for a,n,c in (l.split() for l in FUNCTIONS.splitlines())]
TABLE_VA = 0x8CE008
MANAGER_VA = 0xBA6748
PAGE_SIZE = 0xE2
ITEM_SIZE = 0x12
