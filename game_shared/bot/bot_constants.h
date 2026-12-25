//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef BOT_CONSTANTS_H
#define BOT_CONSTANTS_H

#define BOT_MAX_CLIENTS 32

#define BOT_VERSION_MAJOR			1
#define BOT_VERSION_MINOR			50

enum BotDifficultyType
{
	BOT_EASY = 0,
	BOT_NORMAL = 1,
	BOT_HARD = 2,
	BOT_EXPERT = 3,

	NUM_DIFFICULTY_LEVELS
};

#ifdef DEFINE_DIFFICULTY_NAMES
	char *BotDifficultyName[] = 
	{
		"EASY", "NORMAL", "HARD", "EXPERT", NULL
	};
#else
	extern char *BotDifficultyName[];
#endif

#endif
