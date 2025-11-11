#ifndef LEXERMODULE_H
#define LEXERMODULE_H

class LexerModule
{
public:
    LexerModule();
    int GetLanguage() const {
        return 0;
    }
    const char *languageName;
    int language;
private:
    const char *languageName_;
};

#endif // LEXERMODULE_H
