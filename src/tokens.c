/* Map a token number to its printed name, used by the lexer test driver. */
#include "tokens.h"

const char *token_name(int code)
{
    switch (code) {
    case 0:                 return "EOF";
    case TOK_AAGHAZ:        return "aaghaz";
    case TOK_ANJAAM:        return "anjaam";
    case TOK_ADAD:          return "adad";
    case TOK_ASHARIYA:      return "ashariya";
    case TOK_HARF:          return "harf";
    case TOK_JUMLA:         return "jumla";
    case TOK_FAISLA:        return "faisla";
    case TOK_KHALI:         return "khali";
    case TOK_HAAN:          return "haan";
    case TOK_NAA:           return "naa";
    case TOK_AGAR:          return "agar";
    case TOK_WARNA:         return "warna";
    case TOK_CHUNAO:        return "chunao";
    case TOK_SURAT:         return "surat";
    case TOK_BAQI:          return "baqi";
    case TOK_DOHRAO:        return "dohrao";
    case TOK_JABTAK:        return "jabtak";
    case TOK_KARO:          return "karo";
    case TOK_RUKO:          return "ruko";
    case TOK_AGLA:          return "agla";
    case TOK_KAAM:          return "kaam";
    case TOK_WAPAS:         return "wapas";
    case TOK_LIKHO:         return "likho";
    case TOK_PUCHO:         return "pucho";
    case TOK_QATAR:         return "qatar";
    case TOK_AUR:           return "aur";
    case TOK_YA:            return "ya";
    case TOK_NA:            return "na";
    case TOK_KOHLI:         return "kohli";
    case TOK_ID:            return "ID";
    case TOK_INT:           return "INT";
    case TOK_FLOAT:         return "FLOAT";
    case TOK_CHAR:          return "CHAR";
    case TOK_STRING:        return "STRING";
    case TOK_PLUS:          return "+";
    case TOK_MINUS:         return "-";
    case TOK_STAR:          return "*";
    case TOK_SLASH:         return "/";
    case TOK_PERCENT:       return "%";
    case TOK_POW:           return "**";
    case TOK_GT:            return ">";
    case TOK_LT:            return "<";
    case TOK_GE:            return ">=";
    case TOK_LE:            return "<=";
    case TOK_EQ:            return "==";
    case TOK_NE:            return "!=";
    case TOK_ASSIGN:        return "=";
    case TOK_PLUS_ASSIGN:   return "+=";
    case TOK_MINUS_ASSIGN:  return "-=";
    case TOK_STAR_ASSIGN:   return "*=";
    case TOK_SLASH_ASSIGN:  return "/=";
    case TOK_PERCENT_ASSIGN: return "%=";
    case TOK_INC:           return "++";
    case TOK_DEC:           return "--";
    case TOK_LPAREN:        return "(";
    case TOK_RPAREN:        return ")";
    case TOK_LBRACE:        return "{";
    case TOK_RBRACE:        return "}";
    case TOK_LBRACKET:      return "[";
    case TOK_RBRACKET:      return "]";
    case TOK_SEMI:          return ";";
    case TOK_COMMA:         return ",";
    case TOK_COLON:         return ":";
    default:                return "UNKNOWN";
    }
}
