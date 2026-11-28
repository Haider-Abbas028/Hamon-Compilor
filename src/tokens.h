/* Token numbers shared by the lexer, the future parser and the token dumper. */
#ifndef HAMON_TOKENS_H
#define HAMON_TOKENS_H

/* Start at 258 so tokens never clash with ASCII character codes. */

/* Keywords, spec section 2. */
#define TOK_AAGHAZ        258
#define TOK_ANJAAM        259
#define TOK_ADAD          260
#define TOK_ASHARIYA      261
#define TOK_HARF          262
#define TOK_JUMLA         263
#define TOK_FAISLA        264
#define TOK_KHALI         265
#define TOK_HAAN          266
#define TOK_NAA           267
#define TOK_AGAR          268
#define TOK_WARNA         269
#define TOK_CHUNAO        270
#define TOK_SURAT         271
#define TOK_BAQI          272
#define TOK_DOHRAO        273
#define TOK_JABTAK        274
#define TOK_KARO          275
#define TOK_RUKO          276
#define TOK_AGLA          277
#define TOK_KAAM          278
#define TOK_WAPAS         279
#define TOK_LIKHO         280
#define TOK_PUCHO         281
#define TOK_QATAR         282
#define TOK_AUR           283
#define TOK_YA            284
#define TOK_NA            285
#define TOK_KOHLI         286

/* Literals. */
#define TOK_ID            287
#define TOK_INT           288
#define TOK_FLOAT         289
#define TOK_CHAR          290
#define TOK_STRING        291

/* Operators. */
#define TOK_PLUS          292
#define TOK_MINUS         293
#define TOK_STAR          294
#define TOK_SLASH         295
#define TOK_PERCENT       296
#define TOK_POW           297
#define TOK_GT            298
#define TOK_LT            299
#define TOK_GE            300
#define TOK_LE            301
#define TOK_EQ            302
#define TOK_NE            303
#define TOK_ASSIGN        304
#define TOK_PLUS_ASSIGN   305
#define TOK_MINUS_ASSIGN  306
#define TOK_STAR_ASSIGN   307
#define TOK_SLASH_ASSIGN  308
#define TOK_PERCENT_ASSIGN 309
#define TOK_INC           310
#define TOK_DEC           311

/* Delimiters. */
#define TOK_LPAREN        312
#define TOK_RPAREN        313
#define TOK_LBRACE        314
#define TOK_RBRACE        315
#define TOK_LBRACKET      316
#define TOK_RBRACKET      317
#define TOK_SEMI          318
#define TOK_COMMA         319
#define TOK_COLON         320

/* Return a readable name for a token number, for the token dump. */
const char *token_name(int code);

#endif
