#include <inttypes.h>
#include "Themes.h"

// COLORS
static const uint32_t one_true_red = 0xcd1818;
static const uint32_t one_true_green = 0x30cb3f;
static const uint32_t white = 0xFFFFFF;
static const uint32_t black = 0x000000;
static const uint32_t cyan = 0x3FFFFF;
static const uint32_t dark_cyan = 0x00A4B3;
static const uint32_t red = 0xFF0000;
static const uint32_t green = 0x00FF00;
static const uint32_t orange = 0xD67022;

static const uint32_t instrYellow = 0xfef749;

static const uint32_t grey_08 = 0x080808;
static const uint32_t grey_0A = 0x0A0A0A;
static const uint32_t grey_12 = 0x121212;
static const uint32_t grey_22 = 0x222222;
static const uint32_t grey_32 = 0x323132;
static const uint32_t grey_33 = 0x333333;
static const uint32_t grey_3F = 0x3F3F3F;
static const uint32_t grey_44 = 0x444344;
static const uint32_t grey_57 = 0x575757;
static const uint32_t grey_77 = 0x777777;
static const uint32_t grey_90 = 0x909090;

static const uint32_t grey_X0A = 0xC0C0C0;
static const uint32_t grey_X12 = 0xA8A8A8;
static const uint32_t grey_X22 = 0x7E7E7E;
static const uint32_t grey_X32 = 0x6E6E6E;
static const uint32_t grey_X3F = 0x616161;
static const uint32_t grey_X44 = 0x5C5C5C;
static const uint32_t grey_X77 = 0x292929;

// clang-format off

const Theme themeDefault =
{
	black,
	//------------------------------
                                        // tekst         tło           ramka         tekst2
	{ white,        grey_08,      white,        white},
	{ white,        grey_08,      one_true_red, white},

    { grey_77,      grey_32,      one_true_red, white},
    { grey_33,      grey_32,      one_true_red, grey_57},
    { grey_77,      grey_32,      one_true_red, grey_77},
    { grey_33,      grey_32,      one_true_red, grey_33},
	{ grey_77,      grey_22,      one_true_red, grey_77},
	{ grey_77,      one_true_red, one_true_red, grey_77},
    { grey_77,      grey_32,      one_true_red, one_true_red},
    { one_true_red, one_true_red, one_true_red, one_true_red},
    { grey_77,      one_true_red, one_true_red, white},
    { black,        one_true_red, one_true_red, black},
	{ white,        grey_0A,      red,          black},


	{ white,        grey_0A,      red,     black},


	{ grey_77,      grey_0A,      one_true_red},

	                                    // text          box-bg        box-sel       bg         frame          dots-bg   dots-sel
	{ white,        grey_22,      grey_32,      black,     one_true_red,  grey_12,  grey_77},

	                                    // text          active img    non-active img  active square  non-active sqr   frame
	{ white,        grey_32,      white,          white,         grey_32,         one_true_red, },

                                        // kolor główny, kolor dod. 1, kolor dod. 2, kontener, tło
	{ white,        red,          green,        grey_08,  grey_0A},
	{ grey_22,      red,          green,        grey_08,  grey_0A},

                                         // frameNormal, frameSelect,  listScrollBar,  listBg,   fontNormal, fontSelection,  scrollParCont
	{ white,        white,        grey_57,        grey_0A,  white,      white,          black},
	{ grey_22,      white,        grey_57,        grey_0A,  grey_22,    grey_22,        black},
	{ one_true_red, one_true_red, grey_57,        grey_0A,  white,      one_true_green, black},
	{ white,        white,        grey_57,        grey_0A,  white,      one_true_green, black},
    { one_true_red, one_true_red, grey_57,        grey_0A,  white,      white,          black},
    { white,        white,        grey_57,        grey_0A,  white,      white,          black},

	                                    // tekst         kontener      ramka          zaznaczenie  tło
	{ white,        grey_08,      one_true_red,  grey_22,     grey_0A},

    { one_true_red,   grey_3F},
    { one_true_green, grey_3F},

                                        // klawisze      tekst         ramka
	{ grey_0A,      white,        one_true_red},

	//------------------------------

    { black,        white,        one_true_red, black},
    { white,        black,        grey_57,      grey_0A,  white,    white,        black}, // activeListColors
    { white,        grey_0A,      red , 		 black},
    { white,        grey_0A,      one_true_red}, // valueLabelColorsEdit

    { grey_0A,      white,        one_true_red},

										 // text         bg            text 2
	{ grey_77,      grey_08,      white},

    { grey_22,      grey_22,      white,        grey_12},
                                        // text          bg            shadow
	{ white,        grey_22,      black},

	                                    // tlo           ramka         pasek/tekst
	{ grey_22,      grey_22,      white},

	{ white,        white},

	//------------------------------
                                        // 0                1         2         3            4         5         6             7              8
                                        // nazwy tr,        backgr,   nuta,     instr,       FX 1,     FX 2,     nuta nieakt,  instr nieakt,  FX 1 nieakt,
	{ black,           grey_08,  0x00e8be, instrYellow, 0xbb58f1, 0x57f1ff, 0x003933,     0x453b1b,      0x321f3a,
			                            // 9                10             11         12            13         14         15              16
			                            // FX 2 nieakt,     zaznaczenie,   podziałka, track nieakt, playhead,  txt zazn., podziałka pion, step num
			                               0x183744,        one_true_red,  0x0e0e0e,  0x171717,     black,     white,     black,          grey_57,
                                        // 17               18         19              20
								        // green mode,      unfocused  track aktywnny  trackend
								           one_true_green,  grey_44,   grey_57,        instrYellow},

	{ white,        black,    red,   white},

                                        // texty        activ bar/block  scroll     tlo        noact text    editmode        scroll bg   playhead/mute     emptytrack   playhead/activ bar
	{ white,       white,           grey_57,   grey_0A,   grey_33,      one_true_red,   black,      grey_44,          grey_12,     one_true_green},


	{ white,        grey_0A,      red,          black },
    { grey_0A,      white,        one_true_red },
    { white,        grey_22,      one_true_red, white},


    { white,        one_true_red, one_true_green, grey_08,  grey_0A},
    { one_true_red, one_true_red, one_true_red,   grey_08,  grey_0A},


    { white,        grey_12,      red,             white},
	{ white,        grey_0A,      one_true_green  },
	{ white,        grey_0A,      one_true_red    },


	{ white,        white},

	//------------------------------

    { white,        grey_77},
    { white,        grey_0A,      one_true_red,    one_true_green},
    { white,        one_true_red},
    { cyan,         grey_22},
    { white,        white},
    { instrYellow,     one_true_red, one_true_green },

	//------------------------------

	{ grey_90, green, red},

	{ black,        white,        one_true_red, black},


    // bars colors
    white,
    one_true_red,
	orange,
	instrYellow,
	one_true_green,
    cyan,
    grey_22,

    1,
    1,
    1,
    1,
    { grey_77,      grey_22,      grey_77,      grey_22},
};

// clang-format on

static const uint32_t grey_71 = 0x717171;
static const uint32_t grey_C9CA = 0xC9C9CA;

static const uint32_t background = 0x4B4B4B;

static const uint32_t block = 0x3E3E3E;
static const uint32_t dark_block = 0x303030;

static const uint32_t active_object = 0xC9C9CA;
static const uint32_t inactive_object = 0x303030;

static const uint32_t bright = 0xB9B9BA;

static const uint32_t bright_text = 0xC9C9CA;
static const uint32_t active_text = white;
static const uint32_t inactive_text = 0x303030;
static const uint32_t two_true_red = 0xdd2020;

// clang-format off

const Theme themeWhiteout =
{
	background,
	//------------------------------
                                        // tekst          tło            ramka             tekst2
	{ black,         bright,        white,            white},
	{ black,         bright,        two_true_red,     white},

    { active_text,   grey_X32,      two_true_red,     active_text},
    { inactive_text, grey_X32,      two_true_red,     inactive_text},
    { active_text,   grey_X32,      two_true_red,     active_text},
    { inactive_text, grey_X32,      two_true_red,     inactive_text},
	{ active_text,   grey_X77,      two_true_red,     active_text},
	{ active_text,   two_true_red,  two_true_red,     active_text},
    { active_text,   grey_X32,      two_true_red,     two_true_red},
    { two_true_red,  two_true_red,  two_true_red,     two_true_red},
    { active_text,   two_true_red,  two_true_red,     active_text},
    { active_text,   0xC64E4D,      two_true_red,     active_text},

    { active_text,   block,         two_true_red,     active_text},

	{ white,        grey_0A,      red,     black},

                                        // linie         tło            ramka
	{ grey_71,      background,    two_true_red},

                                        // text          box1-bg       box2-sel     bg       frame           dots-bg     dots-sel
    { grey_22,      grey_X22,     grey_X44,    black,   one_true_red,   grey_X77,   grey_X12},

                                        // text          active img    non-active img  active square  non-active sqr   frame
    { white,        grey_32,      white,          white,         grey_32,         one_true_red, },

                                        // kolor główny,       kolor dod. 1,      kolor dod. 2,          kontener,  tło
	{ active_object,      two_true_red,      one_true_green,        block,     block},
	{ inactive_object,    two_true_red,      one_true_green,        block,     block},

	                                     // frameNormal,  frameSelection, listScrollBar,  listBg,   fontNormal,  fontSelection,  scrollParCont
	{ active_object, active_object,  grey_X77,       block,    bright_text, bright_text,    grey_X22},
	{ grey_X22,      active_object,  grey_X77,       block,  	0x303030,    0x303030,       grey_X22},
	{ active_object, two_true_red,   grey_X77,       block,  	bright_text, one_true_green, grey_X22},
	{ active_object, active_object,  grey_X77,       block,  	bright_text, one_true_green, grey_X22},
    { active_object, two_true_red,   grey_X77,       block,  	bright_text, bright_text,    grey_X22},
    { active_object, active_object,  grey_X77,       block,  	bright_text, bright_text,    grey_X22},

	                                    // tekst          kontener   ramka             zaznaczenie        tło
	{ active_text,   block,     two_true_red,     background,        background},

    { two_true_red,           grey_X3F},
    { one_true_green,         grey_X3F},

                                        // klawisze       tekst              ramka
	{ block,         active_text,     two_true_red},

	//------------------------------

    { active_text,   background,   two_true_red,    black},
                                        // listItemFr,    listItemFrBg, listScrollBar,   listBg,    fontList,        select,        scrollParCont
    { active_object, background,   grey_X77,        block,     active_text,     active_text,   grey_X22},
    { active_text,   block,        two_true_red,    black},
    { active_text,   block,        two_true_red},

    { block,         active_text,  two_true_red},

	 	 	 	 	 	 	 	 	 	 // text         bg             text 2
    { grey_C9CA,   background,     active_text},

    { grey_X22,      background,   active_object,   block},
    { active_text,   background,   two_true_red},

                                        // tlo            ramka          pasek/tekst
	{ grey_X22,      background,      active_text},

	{ active_text, active_text},

	//------------------------------
                                        // 0            1           2            3              4             5              6               7               8
                                        // nazwy tr,    backgr,     nuta,        instr,         FX 1,         FX 2,          nuta nieakt,    instr nieakt,   FX 1 nieakt,
	{ active_text, block,      active_text, active_text,   active_text,  active_text,   active_text,    active_text,    active_text,
			                            // 9            10             11          12             13                14         15              16
			                            // FX 2 nieakt, zaznaczenie,   podziałka,  track nieakt,  playhead,         txt zazn., podziałka pion  step num
			                               active_text, two_true_red,  0x454545,   inactive_text, inactive_object,  black,     grey_71,        active_text,
	                                    // 17               18         19                  20
								        // green mode       white mode     track aktywnny  trackend
								           one_true_green,  active_text,   dark_block,     instrYellow },

	{ black,        background,        two_true_red,    black},

	                                    // texty         activ bar/block  scroll      tlo         noact text       editmode        scroll bg   playhead/mute      emptytrack  playhead/activ bar
	{ active_text,  active_object,   grey_X77,   background, inactive_object, two_true_red,   grey_X22,   inactive_object,   block,      one_true_green},


	{ active_text,  grey_X0A,      two_true_red,      active_text},
	{ grey_X0A,     black,         two_true_red},
    { active_text,  grey_X22,      two_true_red,      black},

                                        // kolor główny,    kolor dod. 1,    kolor dod. 2,    kontener,    tło
    { active_object,   two_true_red,    one_true_green,  block,       block},
    { two_true_red,    two_true_red,    two_true_red,    block,       block},


    { bright_text,      grey_X12,      two_true_red,        black},
    { bright_text,      block,         one_true_green       },
    { bright_text,      block,         two_true_red         },

	{ active_text,      active_object},

	//------------------------------

    { active_object,    grey_77},
    { white,            grey_0A,       two_true_red,        one_true_green},
    { black,            two_true_red},
    { cyan,             grey_X22},
    { black,            black},
    { instrYellow,         two_true_red,  one_true_green  },

	//------------------------------

	{grey_90, green, red},

	{ active_text,        black,         two_true_red,         active_text},


    // bars colors
    active_object,
    two_true_red,
	orange,
	instrYellow,
	one_true_green,
    dark_cyan,
    inactive_object,

    0,
    0,
    1,
    1,
    { active_text,   grey_X32,      active_text,      grey_X32},
};

// clang-format on

static const uint32_t patt_text = 0xD0D0D0;
static const uint32_t patt_text2 = 0x454545;

// clang-format off

const Theme themeAnniversary=
{
	black,
	//------------------------------
                                        // tekst          tło            ramka             tekst2
	{ white,         black,         white,            white},
	{ white,         black,         two_true_red,     white},

    { active_text,   grey_X32,      two_true_red,     active_text},
    { inactive_text, grey_X32,      two_true_red,     inactive_text},
    { active_text,   grey_X32,      two_true_red,     active_text},
    { inactive_text, grey_X32,      two_true_red,     inactive_text},
	{ active_text,   grey_X77,      two_true_red,     active_text},
	{ active_text,   two_true_red,  two_true_red,     active_text},
    { active_text,   grey_X32,      two_true_red,     two_true_red},
    { two_true_red,  two_true_red,  two_true_red,     two_true_red},
    { active_text,   two_true_red,  two_true_red,     active_text},
    { active_text,   0xC64E4D,      two_true_red,     active_text},

    { active_text,   black,         two_true_red,     active_text},

	{ white,        grey_0A,      red,     black},

                                        // linie         tło            ramka
	{ black,        black,         two_true_red},

                                        // text          box-bg        box-sel       bg         frame          dots-bg   dots-sel
    { white,        grey_22,      grey_32,      black,     one_true_red,  grey_12,  grey_77},

                                        // text          active img    non-active img  active square  non-active sqr   frame
    { white,        grey_32,      white,          white,         grey_32,         one_true_red, },

                                        // kolor główny,       kolor dod. 1,      kolor dod. 2,          kontener,  tło
	{ active_object,      two_true_red,      one_true_green,        black,     black},
	{ inactive_object,    two_true_red,      one_true_green,        black,     black},

	                                     // frameNormal,  frameSelection, listScrollBar, listBg,   fontNormal,   fontSelection,  scrollParCont
	{ active_object, active_object,  grey_57,       black,    bright_text,  bright_text,    black},
	{ grey_X22,      active_object,  grey_57,       black,  	0x303030,    0x303030,       black},
	{ active_object, two_true_red,   grey_57,       black,  	bright_text, one_true_green, black},
	{ active_object, active_object,  grey_57,       black,  	bright_text, one_true_green, black},
    { active_object, two_true_red,   grey_57,       black,  	bright_text, bright_text,    black},
    { active_object, active_object,  grey_57,       black,  	bright_text, bright_text,    black},

	                                    // tekst          kontener   ramka             zaznaczenie        tło
	{ active_text,   black,     two_true_red,     background,        background},

    { two_true_red,           grey_X3F},
    { one_true_green,         grey_X3F},

                                        // klawisze       tekst              ramka
	{ block,         active_text,     two_true_red},

	//------------------------------

    { active_text,   black,   two_true_red,         black},
                                        // listItemFr,    listItemFrBg, listScrollBar,   listBg,    fontList,        select,        scrollParCont
    { active_object, black,        grey_57,         black,     active_text,     active_text,   black},
    { active_text,   black,        two_true_red,    black},
    { active_text,   black,        two_true_red},

    { black,         active_text, two_true_red},
	                                     // text          bg            text 2
    { active_text,   black,       active_text},

    { grey_22,       grey_22,      white,        grey_12},

    { active_text,   background,   two_true_red},

                                        // tlo           ramka         pasek/tekst
    { grey_22,      grey_22,      white},

	{ active_text, active_text},

	//------------------------------
                                        // 0            1           2            3             4             5              6               7               8
                                        // nazwy tr,    backgr,     nuta,        instr,        FX 1,         FX 2,          nuta nieakt,    instr nieakt,   FX 1 nieakt,
	{ patt_text,   grey_08,    patt_text,   patt_text,    patt_text,     patt_text,    patt_text2,     patt_text2,     patt_text2,
			                            // 9            10             11          12             13                14         15              16
			                            // FX 2 nieakt,   zaznaczenie,   podziałka,  track nieakt,  playhead,       txt zazn., podziałka pion  step num
			                               patt_text2,    two_true_red,  0x0e0e0e,   0x171717,      grey_22,        black,     black,          bright_text,
	                                    // 17               18         19                  20
								        // green mode       white mode     track aktywnny  trackend
								           one_true_green,  active_text,   dark_block,     instrYellow },

	{ black,        black,        two_true_red,    black},

                                        // texty        activ bar/block  scroll     tlo        noact text    editmode        scroll bg   playhead/mute     emptytrack   playhead/activ bar
    { white,       white,           grey_57,   black,     grey_33,      one_true_red,   black,      grey_44,          grey_12,     one_true_green},


	{ active_text,  grey_X0A,      two_true_red,      active_text},
	{ grey_X0A,     black,         two_true_red},
    { active_text,  grey_X22,      two_true_red,      black},

                                        // kolor główny,    kolor dod. 1,    kolor dod. 2,    kontener,    tło
    { active_object,   two_true_red,    one_true_green,  black,       black},
    { two_true_red,    two_true_red,    two_true_red,    black,       black},


    { bright_text,      grey_X12,      two_true_red,        black},
    { bright_text,      black,         one_true_green       },
    { bright_text,      black,         two_true_red         },

	{ active_text,      active_object},

	//------------------------------

    { active_object,    grey_77},
    { white,            grey_0A,       two_true_red,        one_true_green},
    { black,            two_true_red},
    { cyan,             grey_X22},
    { black,            black},
    { instrYellow,         two_true_red,  one_true_green  },

	//------------------------------

	{ grey_90, white, red},

	{ active_text,        black,         two_true_red,         active_text},


    // bars colors
    active_object,
    two_true_red,
	orange,
	instrYellow,
	one_true_green,
    dark_cyan,
    inactive_object,

    0,
    0,
    0,
    0,
    { active_text,   grey_X32,      active_text,      grey_X32},
};

Theme themeCustom = themeDefault;

// clang-format on
