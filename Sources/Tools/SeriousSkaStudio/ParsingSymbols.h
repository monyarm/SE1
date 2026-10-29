/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

// needed for parser and scanner
// the parser's and scanner's own names (ska_yy*), apart from the engine's
#define yyparse   ska_yyparse
#define yylex     ska_yylex
#define yyerror   ska_yyerror
#define yyrestart ska_yyrestart
#define yyin      ska_yyin
#define yylval    ska_yylval
#define yychar    ska_yychar
#define yynerrs   ska_yynerrs
#define yydebug   ska_yydebug
extern int yylex(void);
extern void yyerror(const char *strFormat, ...);
extern int yyparse(void);
extern void yyrestart(FILE *f);
extern FILE *yyin;

#define YY_NEVER_INTERACTIVE 1
// an ASCII source (game-relative) opened for the scanner; NULL when it is not a
// file on disk. fnmFull gets its path.
extern FILE *SkaOpenSource(const CTFileName &fnm, CTFileName &fnmFull);
#define MAX_INCLUDE_DEPTH 32

// temporary values for parsing
extern INDEX _yy_iLine;
extern CMesh *_yy_pMesh;
extern CSkeleton *_yy_pSkeleton;
extern CAnimSet *_yy_pAnimSet;
extern INDEX _yy_iIndex;
extern INDEX _yy_jIndex;
extern INDEX _yy_iWIndex; // index for weightmaps
extern INDEX _yy_iMIndex; // index for mophmaps
