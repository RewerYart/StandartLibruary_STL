
#include <windows.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <map>
#include <vector>


std::vector<char32_t> Utf8Decode(const std::string& s)
{
    std::vector<char32_t> result;
    size_t i = 0;
    size_t n = s.size();

    while (i < n)
    {
        unsigned char b0 = static_cast<unsigned char>(s[i]);
        char32_t cp = 0;
        size_t len = 0;

        if (b0 < 0x80) { cp = b0; len = 1; }
        else if ((b0 & 0xE0) == 0xC0) { cp = b0 & 0x1F; len = 2; }
        else if ((b0 & 0xF0) == 0xE0) { cp = b0 & 0x0F; len = 3; }
        else if ((b0 & 0xF8) == 0xF0) { cp = b0 & 0x07; len = 4; }
        else { ++i; continue; } 

        if (i + len > n) { break; } 

        bool valid = true;
        for (size_t k = 1; k < len; ++k)
        {
            unsigned char bk = static_cast<unsigned char>(s[i + k]);
            if ((bk & 0xC0) != 0x80) { valid = false; break; }
            cp = (cp << 6) | (bk & 0x3F);
        }

        if (!valid) { ++i; continue; }

        result.push_back(cp);
        i += len;
    }

    return result;
}

std::string Utf8Encode(char32_t cp)
{
    std::string out;

    if (cp < 0x80)
    {
        out += static_cast<char>(cp);
    }
    else if (cp < 0x800)
    {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
    else if (cp < 0x10000)
    {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
    else
    {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }

    return out;
}

// Буква: ASCII A-Z/a-z или кириллица (0x0400-0x04FF, охватывает рус./укр. алфавиты).
bool IsWordChar(char32_t cp)
{
    bool isAsciiLetter = (cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z');
    bool isCyrillic = (cp >= 0x0400 && cp <= 0x04FF);
    return isAsciiLetter || isCyrillic;
}

char32_t ToLowerCp(char32_t cp)
{
    if (cp >= 'A' && cp <= 'Z') return cp + 32;
    if (cp >= 0x0410 && cp <= 0x042F) return cp + 0x20;
    if (cp >= 0x0400 && cp <= 0x040F) return cp + 0x50;
    if (cp == 0x0490) return 0x0491;
    return cp;
}


bool ReadFile(const std::string& path, std::string& outText)
{
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open())
    {
        return false;
    }

    std::ostringstream buffer;
    buffer << ifs.rdbuf();
    outText = buffer.str();

    if (outText.size() >= 3 &&
        static_cast<unsigned char>(outText[0]) == 0xEF &&
        static_cast<unsigned char>(outText[1]) == 0xBB &&
        static_cast<unsigned char>(outText[2]) == 0xBF)
    {
        outText.erase(0, 3);
    }

    return true;
}


std::vector<std::string> Tokenize(const std::string& utf8Text)
{
    std::vector<std::string> words;
    std::vector<char32_t> codepoints = Utf8Decode(utf8Text);

    std::string currentWord;
    for (char32_t cp : codepoints)
    {
        if (IsWordChar(cp))
        {
            currentWord += Utf8Encode(ToLowerCp(cp));
        }
        else if (!currentWord.empty())
        {
            words.push_back(currentWord);
            currentWord.clear();
        }
    }
    if (!currentWord.empty())
    {
        words.push_back(currentWord);
    }

    return words;
}

std::map<std::string, int> BuildFrequencyMap(const std::vector<std::string>& words)
{
    std::map<std::string, int> freq;
    for (const auto& word : words)
    {
        ++freq[word];
    }
    return freq;
}

std::vector<std::pair<std::string, int>> FindMostFrequent(const std::map<std::string, int>& freq)
{
    int maxCount = 0;
    for (const auto& entry : freq)
    {
        if (entry.second > maxCount)
        {
            maxCount = entry.second;
        }
    }

    std::vector<std::pair<std::string, int>> top;
    for (const auto& entry : freq)
    {
        if (entry.second == maxCount)
        {
            top.push_back(entry);
        }
    }
    return top;
}

void PrintReport(std::ostream& out, const std::map<std::string, int>& freq,
    const std::vector<std::pair<std::string, int>>& top, size_t totalWords)
{
    out << "=== Частотный словарь слов ===\n";
    out << "Всего слов: " << totalWords << "\n";
    out << "Уникальных слов: " << freq.size() << "\n\n";

    out << "--- Все слова (по алфавиту) ---\n";
    for (const auto& entry : freq)
    {
        out << entry.first << " - " << entry.second << "\n";
    }

    out << "\n--- Наиболее часто встречающееся слово" << (top.size() > 1 ? "(-а)" : "") << " ---\n";
    for (const auto& entry : top)
    {
        out << entry.first << " - " << entry.second << "\n";
    }
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    std::string inputPath;
    std::cout << "Введите путь к файлу с исходным текстом: ";
    std::getline(std::cin, inputPath);

    std::string text;
    if (!ReadFile(inputPath, text))
    {
        std::cout << "Не удалось открыть файл: " << inputPath << "\n";
        return 1;
    }

    std::vector<std::string> words = Tokenize(text);
    if (words.empty())
    {
        std::cout << "В файле не найдено ни одного слова.\n";
        return 0;
    }

    std::map<std::string, int> freq = BuildFrequencyMap(words);
    std::vector<std::pair<std::string, int>> top = FindMostFrequent(freq);

    PrintReport(std::cout, freq, top, words.size());

    std::string outputPath;
    std::cout << "\nВведите путь к файлу для записи результата: ";
    std::getline(std::cin, outputPath);

    std::ofstream ofs(outputPath, std::ios::binary);
    if (!ofs.is_open())
    {
        std::cout << "Не удалось создать файл: " << outputPath << "\n";
        return 1;
    }

    ofs << "\xEF\xBB\xBF"; // UTF-8 BOM для корректного открытия в Блокноте
    PrintReport(ofs, freq, top, words.size());
    ofs.close();

    std::cout << "Результат записан в файл: " << outputPath << "\n";

    return 0;
}
