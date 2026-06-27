/*
 * ================================
 *		Subtitle System
 * -----------------------------------------------------------------------------------------------------------------
 * Half-Life Extended code by Bacontsu, Copyright 2022. Feel free to use/modify this as long as credit provided
 * -----------------------------------------------------------------------------------------------------------------
 *	this file contains the code for subtitle system that being used in the mod, the whole parsing and rendering is
 *	being done at this exact file.
 *
 *	Much credits to Windawz for debugging and testing the entire thing, aswell as fixing the parser.
 *	Added to this mod by ConTraZ_VII
 *
 */
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string_view>
#include <iostream>
#include <fstream>
#include <sstream>

#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "vgui_int.h"
#include "vgui_TeamFortressViewport.h"
#include "triangleapi.h"
#include "r_studioint.h"
#include "com_model.h"
#include "UserMessages.h"

extern engine_studio_api_t IEngineStudio;
client_textmessage_t g_pHudMessage;

using namespace std;
string subtitleContent;

DECLARE_MESSAGE(m_Subtitle, Subtitle)

void DrawBackground(float xmin, float ymin, float xmax, float ymax)
{
	// setup
	gEngfuncs.pTriAPI->RenderMode(kRenderTransTexture);
	gEngfuncs.pTriAPI->Brightness(1.0f);
	gEngfuncs.pTriAPI->Color4ub(CVAR_GET_FLOAT("cl_subtitle_red"), CVAR_GET_FLOAT("cl_subtitle_green"), CVAR_GET_FLOAT("cl_subtitle_blue"), 255);
	gEngfuncs.pTriAPI->CullFace(TRI_NONE);
	gEngfuncs.pTriAPI->SpriteTexture((struct model_s*)gEngfuncs.GetSpritePointer(SPR_Load("sprites/subtitle.spr")), 0);

	// start drawing
	gEngfuncs.pTriAPI->Begin(TRI_QUADS);

	// top left
	gEngfuncs.pTriAPI->TexCoord2f(0, 0);
	gEngfuncs.pTriAPI->Vertex3f(xmin, ymin, 0);
	// bottom left
	gEngfuncs.pTriAPI->TexCoord2f(0, 1);
	gEngfuncs.pTriAPI->Vertex3f(xmin, ymax, 0);
	// bottom right
	gEngfuncs.pTriAPI->TexCoord2f(1, 1);
	gEngfuncs.pTriAPI->Vertex3f(xmax, ymax, 0);
	// top right
	gEngfuncs.pTriAPI->TexCoord2f(1, 0);
	gEngfuncs.pTriAPI->Vertex3f(xmax, ymin, 0);

	// end
	gEngfuncs.pTriAPI->End();
	gEngfuncs.pTriAPI->RenderMode(kRenderNormal);
}

// DEBUG FUNCTION!!!
void log(string_view funcName, string_view text)
{
	static int counter = 0;

	counter++;
	string fileName;
	fileName += to_string(counter);
	fileName += ". ";
	fileName += funcName;
	fileName += ".txt";

	ofstream stream{fileName};
	if (!stream.is_open())
	{
		return;
	}
	stream << text;
}

size_t UnicodeLength(char* pText)
{
	size_t i = 0;
	size_t count = 0;

	while (pText[i] != '\0')
	{
		if ((pText[i] & 0x80) == 0 || (pText[i] & 0xc0) == 0xc0)
			++count;

		i++;
	}

	return count;
}

string ParseSentence(const string x, const string token, const size_t start)
{
	string saveString;
	for (size_t i = start + token.length(); i < x.length(); i++)
	{
		if (x.at(i) != '{' && x.at(i) != '}')
		{
			saveString += x.at(i);
		}
		else if (x.at(i) == '}')
		{
			break;
		}
	}
	saveString.erase(0, 2); // delete spaces
	return saveString;
}

bool CHudSubtitle::Init()
{
	m_iFlags |= HUD_ACTIVE;
	HOOK_MESSAGE(Subtitle)
	gHUD.AddHudElem(this);

	currOffset = 100;
	offset = 100;

	return 1;
}

bool CHudSubtitle::VidInit()
{
	LoadSubtitleFile(); // load file to buffer
	return 1;
}

bool CHudSubtitle::Draw(float time)
{
	if (!IEngineStudio.IsHardware())
		return 0;

	// calculate rows
	if (subtitleRow5[0] != '\0')
		offset = 0;

	else if (subtitleRow4[0] != '\0')
		offset = 20;

	else if (subtitleRow3[0] != '\0')
		offset = 40;

	else if (subtitleRow2[0] != '\0')
		offset = 60;

	else if (subtitleRow1[0] != '\0')
		offset = 80;

	// gEngfuncs.Con_Printf("normal length %i, unicode length %i \n", strlen(subtitleText1), UnicodeLength(subtitleText1));

	if (isRunning)
	{
		memset(&properties, 0, sizeof(properties));

		// put the text onto the row one by one
		float delay = 3;
		if (m_queueUpdate < gHUD.m_flTime)
		{
			strcpy(subtitleRow1, subtitleText1);
		}
		if (m_queueUpdate + delay < gHUD.m_flTime)
		{
			strcpy(subtitleRow2, subtitleText2);
		}
		if (m_queueUpdate + (delay * 2) < gHUD.m_flTime)
		{
			strcpy(subtitleRow3, subtitleText3);
		}
		if (m_queueUpdate + (delay * 3) < gHUD.m_flTime)
		{
			strcpy(subtitleRow4, subtitleText4);
		}
		if (m_queueUpdate + (delay * 4) < gHUD.m_flTime)
		{
			strcpy(subtitleRow5, subtitleText5);
		}

		// slowly draw
		if (currOffset > offset && m_offsetUpdate < gHUD.m_flTime)
		{
			currOffset -= 300 * gHUD.m_flTimeDelta;

			// clamp
			if (currOffset < offset)
				currOffset = offset;

			m_offsetUpdate = gHUD.m_flTime + 0.005f;
		}

		if (currOffset < offset && m_offsetUpdate < gHUD.m_flTime)
		{
			currOffset += 300 * gHUD.m_flTimeDelta;

			// clamp
			if (currOffset > offset)
				currOffset = offset;

			m_offsetUpdate = gHUD.m_flTime + 0.005f;
		}

		float anchor = 120;
		//float start = (ScreenWidth / 2) - (backgroundLength / 2);
		// float start = 100;

		std::string str1 = subtitleRow1;
		std::string str2 = subtitleRow2;
		std::string str3 = subtitleRow3;
		std::string str4 = subtitleRow4;
		std::string str5 = subtitleRow5;

		int sw = ScreenWidth;
		int sh = ScreenHeight;
		int fh = gHUD.m_iFontHeight;

		int x = sw * 0.25f;
		int xmax = sw * 0.8f;
		int y = sh * 0.9f;

		int len, hei;
		char* text;

		if (!str5.empty())
		{
			text = subtitleRow5;
			gEngfuncs.pfnDrawConsoleStringLen(text, &len, &hei);
			x = sw / 2 - len / 2;
			xmax = sw / 2 + len / 2;

			y -= fh;
			if (CVAR_GET_FLOAT("cl_subtitle_bg") == 1)
				DrawBackground(x, y, xmax, y + fh);
			gHUD.DrawHudString(x, y, 512, subtitleRow5, rValue, gValue, bValue);
		}
		if (!str4.empty())
		{
			text = subtitleRow4;
			gEngfuncs.pfnDrawConsoleStringLen(text, &len, &hei);
			x = sw / 2 - len / 2;
			xmax = sw / 2 + len / 2;

			y -= fh;
			if (CVAR_GET_FLOAT("cl_subtitle_bg") == 1)
				DrawBackground(x, y, xmax, y + fh);
			gHUD.DrawHudString(x, y, 512, subtitleRow4, rValue, gValue, bValue);
		}
		if (!str3.empty())
		{
			text = subtitleRow3;
			gEngfuncs.pfnDrawConsoleStringLen(text, &len, &hei);
			x = sw / 2 - len / 2;
			xmax = sw / 2 + len / 2;

			y -= fh;
			if (CVAR_GET_FLOAT("cl_subtitle_bg") == 1)
				DrawBackground(x, y, xmax, y + fh);
			gHUD.DrawHudString(x, y, 512, subtitleRow3, rValue, gValue, bValue);
		}
		if (!str2.empty())
		{
			text = subtitleRow2;
			gEngfuncs.pfnDrawConsoleStringLen(text, &len, &hei);
			x = sw / 2 - len / 2;
			xmax = sw / 2 + len / 2;

			y -= fh;
			if (CVAR_GET_FLOAT("cl_subtitle_bg") == 1)
				DrawBackground(x, y, xmax, y + fh);
			gHUD.DrawHudString(x, y, 512, subtitleRow2, rValue, gValue, bValue);
		}
		if (!str1.empty())
		{
			text = subtitleRow1;
			gEngfuncs.pfnDrawConsoleStringLen(text, &len, &hei);
			x = sw / 2 - len / 2;
			xmax = sw / 2 + len / 2;

			y -= fh;
			if (CVAR_GET_FLOAT("cl_subtitle_bg") == 1)
				DrawBackground(x, y, xmax, y + fh);
			gHUD.DrawHudString(x, y, 512, subtitleRow1, rValue, gValue, bValue);
		}
		
		//int y = ScreenHeight - anchor + currOffset;

		//DrawBackground(start - 10, y - 50, start + backgroundLength + 10, ScreenHeight - anchor + 70);

		// draw the rows ( yes, they're complicated for no absolute reason and im sorry for that )

		/*
		gHUD.DrawHudString(start, y - 40, 512, subtitleRow1, rValue, gValue, bValue);
		gHUD.DrawHudString(start, y - 20, 512, subtitleRow2, rValue, gValue, bValue);
		gHUD.DrawHudString(start, y, 512, subtitleRow3, rValue, gValue, bValue);
		gHUD.DrawHudString(start, y + 20, 512, subtitleRow4, rValue, gValue, bValue);
		gHUD.DrawHudString(start, y + 40, 512, subtitleRow5, rValue, gValue, bValue);
		*/
	}

	// fix level change
	if (m_StartTime > gHUD.m_flTime)
	{
		m_StartTime = gHUD.m_flTime + m_curTime - m_StartTime + 0.2;
		m_Life = m_StartTime + subtitleLength;
		m_offsetUpdate = m_StartTime;
		m_queueUpdate = m_StartTime;
	}

	if (m_Life <= gHUD.m_flTime)
	{
		memset(&subtitleText1, 0, sizeof(subtitleText1));
		memset(&subtitleText2, 0, sizeof(subtitleText2));
		memset(&subtitleText3, 0, sizeof(subtitleText3));
		memset(&subtitleText4, 0, sizeof(subtitleText4));
		memset(&subtitleText5, 0, sizeof(subtitleText5));

		memset(&subtitleRow1, 0, sizeof(subtitleRow1));
		memset(&subtitleRow2, 0, sizeof(subtitleRow2));
		memset(&subtitleRow3, 0, sizeof(subtitleRow3));
		memset(&subtitleRow4, 0, sizeof(subtitleRow4));
		memset(&subtitleRow5, 0, sizeof(subtitleRow5));

		memset(&properties, 0, sizeof(properties));

		offset = 100;

		if (currOffset == offset)
		{
			currOffset = 100;
			isRunning = false; // we're finished
		}
	}

	m_curTime = gHUD.m_flTime;
	return 1;
}

void CHudSubtitle::MessageAdd(const char* pName)
{
	string tempMessage, subtitleFormat;
	bool isFound = ParseSubtitleFile(pName, tempMessage);
	bool formatFound = ParseSubtitleFile("SubtitleFormat", subtitleFormat);

	if (formatFound)
	{
		Format = subtitleFormat;
	}
	else
	{
		Format = "latin";
	}

	if (isFound)
	{
		if (!isRunning)
			isRunning = true;

		// clear current message
		memset(&subtitleText1, 0, sizeof(subtitleText1));
		memset(&subtitleText2, 0, sizeof(subtitleText2));
		memset(&subtitleText3, 0, sizeof(subtitleText3));
		memset(&subtitleText4, 0, sizeof(subtitleText4));
		memset(&subtitleText5, 0, sizeof(subtitleText5));

		memset(&subtitleRow1, 0, sizeof(subtitleRow1));
		memset(&subtitleRow2, 0, sizeof(subtitleRow2));
		memset(&subtitleRow3, 0, sizeof(subtitleRow3));
		memset(&subtitleRow4, 0, sizeof(subtitleRow4));
		memset(&subtitleRow5, 0, sizeof(subtitleRow5));

		memset(&properties, 0, sizeof(properties));

		subtitleLength = 0;

		// parse spaces
		strcpy(subtitleText1, tempMessage.c_str());

		rValue = 255;
		gValue = 255;
		bValue = 255;

		for (int row = 0; row < 6; row++)
		{
			char* ptr = subtitleArray[row];
			char* ptr2 = subtitleArray[row + 1];

			for (int i = 0; i < MAX_SUBTITLE_LENGTH; i++)
			{
				// check for next line
				if (ptr[i] == '\\' && ptr[i + 1] == 'n' && row < 4)
				{
					for (int j = i + 2; j < MAX_SUBTITLE_LENGTH; j++)
					{
						ptr2[j - (i + 2)] = ptr[j];
					}

					ptr[i] = '\0';

					break;
				}

				// check for properties, and put it to subtitleText4
				if (ptr[i] == '[')
				{
					for (int j = i + 1; j < MAX_SUBTITLE_LENGTH; j++)
					{
						properties[j - (i + 1)] = ptr[j];
					}

					ptr[i] = '\0';

					break;
				}

				// parse properties - check for length value
				if (properties[i] == 'l' && properties[i + 1] == 'e' && properties[i + 2] == 'n' && properties[i + 3] == ':')
				{
					subtitleLength = 0;
					subtitleLength += (properties[i + 4] - '0') * 100;
					subtitleLength += (properties[i + 5] - '0') * 10;
					subtitleLength += (properties[i + 6] - '0') * 1;
				}

				// parse properties - check for color value
				if (properties[i] == 'c' && properties[i + 1] == 'o' && properties[i + 2] == 'l' && properties[i + 3] == 'o' && properties[i + 4] == 'r' && properties[i + 5] == ':')
				{
					// red
					rValue = 0;
					rValue += (properties[i + 6] - '0') * 100;
					rValue += (properties[i + 7] - '0') * 10;
					rValue += (properties[i + 8] - '0') * 1;

					// green
					gValue = 0;
					gValue += (properties[i + 10] - '0') * 100;
					gValue += (properties[i + 11] - '0') * 10;
					gValue += (properties[i + 12] - '0') * 1;

					// blue
					bValue = 0;
					bValue += (properties[i + 14] - '0') * 100;
					bValue += (properties[i + 15] - '0') * 10;
					bValue += (properties[i + 16] - '0') * 1;
				}
			}
		}

		// calculate backdrop
		backgroundLength = UnicodeLength(subtitleText1);

		if (backgroundLength < UnicodeLength(subtitleText2))
			backgroundLength = UnicodeLength(subtitleText2);

		if (backgroundLength < UnicodeLength(subtitleText3))
			backgroundLength = UnicodeLength(subtitleText3);

		if (backgroundLength < UnicodeLength(subtitleText4))
			backgroundLength = UnicodeLength(subtitleText4);

		if (backgroundLength < UnicodeLength(subtitleText5))
			backgroundLength = UnicodeLength(subtitleText5);

		backgroundLength *= 7.5f; // this is latin size

		/*
		if (strlen(subtitleText1) <= UnicodeLength(subtitleText1))
		{
			backgroundLength *= 1;
		}
		else if (strlen(subtitleText1) > UnicodeLength(subtitleText1))
		{
			backgroundLength *= 1.2f;
		}
		*/

		if (Format.find("latin") != string::npos)
		{
			backgroundLength *= 1;
		}
		else if (Format.find("unicode") != string::npos)
		{
			backgroundLength *= 1.2f;
		}

		m_Life = gHUD.m_flTime + subtitleLength;
		m_StartTime = gHUD.m_flTime;
		m_queueUpdate = gHUD.m_flTime;
	}
	else
	{
		if (CVAR_GET_FLOAT("developer") > 0)
		{
			// gEngfuncs.Con_Printf("sentence %s could not be found in the subtitle file!\n", pName);
		}
	}
}

int CHudSubtitle::MsgFunc_Subtitle(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);

	char* pString = READ_STRING();
	MessageAdd(pString);

	// gEngfuncs.Con_Printf("new subtitle!\n");

	return 1;
}

void CHudSubtitle::LoadSubtitleFile()
{
	string path = string(gEngfuncs.pfnGetGameDirectory()) + "/sound/subtitles_" + string(CVAR_GET_STRING("cl_subtitle_language")) + ".txt";
	auto ss = ostringstream{};
	ifstream input_file(path, ios::in | ios::binary);
	if (input_file.is_open())
		ss << input_file.rdbuf();
	else
	{
		// gEngfuncs.Con_Printf("cant find the file %s\n", path.c_str());
		return;
	}

	subtitleContent = ss.str();
}

bool CHudSubtitle::ParseSubtitleFile(const char* sentence, string& output)
{
	const string str1 = string(sentence);

	size_t found = subtitleContent.find(str1);
	if (found != string::npos)
	{
		string returnedSentence = ParseSentence(subtitleContent, str1, found);
		output = returnedSentence;
		return true;
	}
	else
		return false;
}