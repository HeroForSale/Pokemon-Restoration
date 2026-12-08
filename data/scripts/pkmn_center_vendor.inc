@ Pokémon Center service vendor. Stands behind the counter, right of Nurse Joy, in every Hoenn Pokémon Center.
@ To add a service: push another option in PkmnCenterVendor_EventScript_Menu with the next id,
@ add a case for it, and end the service with "goto PkmnCenterVendor_EventScript_AnythingElse".

PkmnCenterVendor_EventScript_Vendor::
	lock
	faceplayer
	message PkmnCenterVendor_Text_Welcome
	waitmessage
	goto PkmnCenterVendor_EventScript_Menu

PkmnCenterVendor_EventScript_AnythingElse::
	message PkmnCenterVendor_Text_AnythingElse
	waitmessage
PkmnCenterVendor_EventScript_Menu::
	dynmultipush PkmnCenterVendor_Text_OptionNature, 0
	dynmultipush PkmnCenterVendor_Text_OptionAbility, 1
	dynmultipush PkmnCenterVendor_Text_OptionStarterEggs, 2
	dynmultipush PkmnCenterVendor_Text_OptionExit, 3
	dynmultistack 0, 0, FALSE, 7, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	switch VAR_RESULT
	case 0, PkmnCenterVendor_EventScript_ChangeNature
	case 1, PkmnCenterVendor_EventScript_ChangeAbility
	case 2, PkmnCenterVendor_EventScript_StarterEggs
	goto PkmnCenterVendor_EventScript_Goodbye

PkmnCenterVendor_EventScript_Goodbye::
	msgbox PkmnCenterVendor_Text_Goodbye, MSGBOX_DEFAULT
	release
	end

@ Service: free nature change
PkmnCenterVendor_EventScript_ChangeNature::
	msgbox PkmnCenterVendor_Text_WhichMon, MSGBOX_DEFAULT
	special ChoosePartyMon
	lock
	faceplayer
	goto_if_ge VAR_0x8004, PARTY_SIZE, PkmnCenterVendor_EventScript_AnythingElse
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_EGG, PkmnCenterVendor_EventScript_NatureEgg
	bufferpartymonnick STR_VAR_1, VAR_0x8004
	callnative NatureVendor_BufferCurrentNature
	message PkmnCenterVendor_Text_WhichNature
	waitmessage
	callnative NatureVendor_PushNatureOptions
	dynmultistack 0, 0, FALSE, 7, FALSE, VAR_0x8005, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, PkmnCenterVendor_EventScript_AnythingElse
	goto_if_eq VAR_RESULT, VAR_0x8005, PkmnCenterVendor_EventScript_SameNature
	copyvar VAR_0x8006, VAR_RESULT
	callnative NatureVendor_BufferNewNature
	msgbox PkmnCenterVendor_Text_ConfirmNature, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PkmnCenterVendor_EventScript_AnythingElse
	callnative NatureVendor_SetNature
	playse SE_SUCCESS
	msgbox PkmnCenterVendor_Text_NatureChanged, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

PkmnCenterVendor_EventScript_NatureEgg::
	msgbox PkmnCenterVendor_Text_NatureEgg, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

PkmnCenterVendor_EventScript_SameNature::
	msgbox PkmnCenterVendor_Text_SameNature, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

@ Service: free ability change (regular or hidden)
PkmnCenterVendor_EventScript_ChangeAbility::
	msgbox PkmnCenterVendor_Text_WhichMonAbility, MSGBOX_DEFAULT
	special ChoosePartyMon
	lock
	faceplayer
	goto_if_ge VAR_0x8004, PARTY_SIZE, PkmnCenterVendor_EventScript_AnythingElse
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_EGG, PkmnCenterVendor_EventScript_AbilityEgg
	bufferpartymonnick STR_VAR_1, VAR_0x8004
	callnative AbilityVendor_BufferCurrentAbility
	goto_if_le VAR_0x8007, 1, PkmnCenterVendor_EventScript_OnlyOneAbility
	message PkmnCenterVendor_Text_WhichAbility
	waitmessage
	callnative AbilityVendor_PushAbilityOptions
	dynmultistack 0, 0, FALSE, 7, FALSE, VAR_0x8005, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, PkmnCenterVendor_EventScript_AnythingElse
	goto_if_eq VAR_RESULT, VAR_0x8005, PkmnCenterVendor_EventScript_SameAbility
	copyvar VAR_0x8006, VAR_RESULT
	callnative AbilityVendor_BufferNewAbility
	msgbox PkmnCenterVendor_Text_ConfirmAbility, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PkmnCenterVendor_EventScript_AnythingElse
	callnative AbilityVendor_SetAbility
	playse SE_SUCCESS
	msgbox PkmnCenterVendor_Text_AbilityChanged, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

PkmnCenterVendor_EventScript_AbilityEgg::
	msgbox PkmnCenterVendor_Text_AbilityEgg, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

PkmnCenterVendor_EventScript_OnlyOneAbility::
	msgbox PkmnCenterVendor_Text_OnlyOneAbility, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

PkmnCenterVendor_EventScript_SameAbility::
	msgbox PkmnCenterVendor_Text_SameAbility, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

@ Service: starter Eggs for shards (src/starter_egg_vendor.c)
PkmnCenterVendor_EventScript_StarterEggs::
	callnative StarterEggs_GiveOwedShards
	goto_if_eq VAR_RESULT, 0, PkmnCenterVendor_EventScript_StarterEggsPickShard
	msgbox PkmnCenterVendor_Text_ShardsFromBirch, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PkmnCenterVendor_Text_ReceivedShards
	waitmessage
	waitfanfare
	msgbox PkmnCenterVendor_Text_ShardsExplained, MSGBOX_DEFAULT
PkmnCenterVendor_EventScript_StarterEggsPickShard::
	message PkmnCenterVendor_Text_WhichShard
	waitmessage
	callnative StarterEggs_PushShardOptions
	dynmultistack 0, 0, FALSE, 7, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, PkmnCenterVendor_EventScript_AnythingElse
	goto_if_eq VAR_RESULT, 3, PkmnCenterVendor_EventScript_AnythingElse
	copyvar VAR_0x8005, VAR_RESULT
PkmnCenterVendor_EventScript_StarterEggsPickBand::
	message PkmnCenterVendor_Text_WhichBand
	waitmessage
	callnative StarterEggs_PushBandOptions
	dynmultistack 0, 0, FALSE, 7, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, PkmnCenterVendor_EventScript_StarterEggsPickShard
	copyvar VAR_0x8006, VAR_RESULT
	goto_if_ge VAR_0x8006, 10, PkmnCenterVendor_EventScript_StarterEggsLocked
	callnative StarterEggs_BufferBandInfo
	msgbox PkmnCenterVendor_Text_BandStarters, MSGBOX_DEFAULT
	call_if_eq VAR_0x8007, TRUE, PkmnCenterVendor_EventScript_StarterEggsShowCaught
	goto_if_eq VAR_0x8008, FALSE, PkmnCenterVendor_EventScript_StarterEggsNoShard
	specialvar VAR_RESULT, CalculatePlayerPartyCount
	goto_if_eq VAR_RESULT, PARTY_SIZE, PkmnCenterVendor_EventScript_StarterEggsPartyFull
	callnative StarterEggs_BufferBandInfo
	msgbox PkmnCenterVendor_Text_ConfirmEgg, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PkmnCenterVendor_EventScript_StarterEggsPickBand
	callnative StarterEggs_GiveEgg
	goto_if_eq VAR_RESULT, FALSE, PkmnCenterVendor_EventScript_AnythingElse
	playfanfare MUS_OBTAIN_ITEM
	message PkmnCenterVendor_Text_ReceivedEgg
	waitmessage
	waitfanfare
	msgbox PkmnCenterVendor_Text_EggHatchSoon, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

PkmnCenterVendor_EventScript_StarterEggsShowCaught::
	callnative StarterEggs_BufferCaught
	msgbox PkmnCenterVendor_Text_AlreadyCaught, MSGBOX_DEFAULT
	callnative StarterEggs_BufferBandInfo
	return

PkmnCenterVendor_EventScript_StarterEggsLocked::
	callnative StarterEggs_BufferLockedBadge
	msgbox PkmnCenterVendor_Text_BandLocked, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_StarterEggsPickBand

PkmnCenterVendor_EventScript_StarterEggsNoShard::
	msgbox PkmnCenterVendor_Text_NoShard, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_StarterEggsPickShard

PkmnCenterVendor_EventScript_StarterEggsPartyFull::
	msgbox PkmnCenterVendor_Text_EggPartyFull, MSGBOX_DEFAULT
	goto PkmnCenterVendor_EventScript_AnythingElse

PkmnCenterVendor_Text_Welcome:
	.string "Hi! I offer special services\n"
	.string "for your Pokémon. What'll it be?$"

PkmnCenterVendor_Text_AnythingElse:
	.string "Anything else I can do for you?$"

PkmnCenterVendor_Text_OptionNature:
	.string "Change nature$"

PkmnCenterVendor_Text_OptionAbility:
	.string "Change ability$"

PkmnCenterVendor_Text_OptionStarterEggs:
	.string "Starter Eggs$"

PkmnCenterVendor_Text_OptionExit:
	.string "Exit$"

PkmnCenterVendor_Text_Goodbye:
	.string "Come back anytime!$"

PkmnCenterVendor_Text_WhichMon:
	.string "Which Pokémon's nature should\n"
	.string "I change? It's free of charge!$"

PkmnCenterVendor_Text_NatureEgg:
	.string "That's an Egg! It doesn't have\n"
	.string "much of a nature yet.$"

PkmnCenterVendor_Text_WhichNature:
	.string "{STR_VAR_1} is {STR_VAR_2} right now.\n"
	.string "Which nature should it have?$"

PkmnCenterVendor_Text_SameNature:
	.string "{STR_VAR_1} already has\n"
	.string "that nature!$"

PkmnCenterVendor_Text_ConfirmNature:
	.string "Change {STR_VAR_1}'s nature\n"
	.string "to {STR_VAR_2}?$"

PkmnCenterVendor_Text_NatureChanged:
	.string "All done! {STR_VAR_1} is\n"
	.string "{STR_VAR_2} now.$"

PkmnCenterVendor_Text_WhichMonAbility:
	.string "Which Pokémon's ability should\n"
	.string "I change? It's free of charge!$"

PkmnCenterVendor_Text_AbilityEgg:
	.string "That's an Egg! Let it hatch\n"
	.string "first, then come back.$"

PkmnCenterVendor_Text_OnlyOneAbility:
	.string "{STR_VAR_1} only has one ability,\n"
	.string "{STR_VAR_2}. Nothing to change!$"

PkmnCenterVendor_Text_WhichAbility:
	.string "{STR_VAR_1} has {STR_VAR_2} now.\n"
	.string "Which ability should it have?$"

PkmnCenterVendor_Text_SameAbility:
	.string "{STR_VAR_1} already has\n"
	.string "that ability!$"

PkmnCenterVendor_Text_ConfirmAbility:
	.string "Change {STR_VAR_1}'s ability\n"
	.string "to {STR_VAR_2}?$"

PkmnCenterVendor_Text_AbilityChanged:
	.string "All done! {STR_VAR_1} has\n"
	.string "{STR_VAR_2} now.$"

PkmnCenterVendor_Text_ShardsFromBirch:
	.string "Oh! Prof. Birch sent shards for\n"
	.string "you. One set for every Badge!$"

PkmnCenterVendor_Text_ReceivedShards:
	.string "{PLAYER} received {STR_VAR_1} Red, Green\n"
	.string "and Blue Shard each!$"

PkmnCenterVendor_Text_ShardsExplained:
	.string "Birch's lab ships starter Eggs\n"
	.string "here. It's one shard per Egg.\p"
	.string "Green is Grass, Red is Fire,\n"
	.string "and Blue is Water.\p"
	.string "What hatches is a surprise!\n"
	.string "More arrive as you earn Badges.$"

PkmnCenterVendor_Text_WhichShard:
	.string "Which shard would you like\n"
	.string "to trade for an Egg?$"

PkmnCenterVendor_Text_WhichBand:
	.string "Eggs from which generations?$"

PkmnCenterVendor_Text_BandStarters:
	.string "{STR_VAR_2} Eggs hatch into\n"
	.string "{STR_VAR_1}.$"

PkmnCenterVendor_Text_AlreadyCaught:
	.string "Already in your Pokédex:\n"
	.string "{STR_VAR_1}.$"

PkmnCenterVendor_Text_BandLocked:
	.string "Those Eggs come after your\n"
	.string "{STR_VAR_1} Badge. Check back then!$"

PkmnCenterVendor_Text_NoShard:
	.string "You don't have a {STR_VAR_3}.$"

PkmnCenterVendor_Text_EggPartyFull:
	.string "Your party is full! Make room\n"
	.string "for the Egg, then come back.$"

PkmnCenterVendor_Text_ConfirmEgg:
	.string "Trade a {STR_VAR_3} for a\n"
	.string "{STR_VAR_2} Egg?$"

PkmnCenterVendor_Text_ReceivedEgg:
	.string "{PLAYER} received an Egg!$"

PkmnCenterVendor_Text_EggHatchSoon:
	.string "Keep it in your party.\n"
	.string "It should hatch quickly!$"
