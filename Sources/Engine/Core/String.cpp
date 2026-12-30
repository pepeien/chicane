#include "Chicane/Core/String.reflected.hpp"

#include <algorithm>

namespace Chicane
{
    static String formatSplittedBlock(const String& inValue, const String inDelimeter)
    {
        if (inValue.isEmpty())
        {
            return "";
        }

        String block = inValue;

        if (block.startsWith(inDelimeter))
        {
            block.erase(0, 1);
        }

        if (block.endsWith(inDelimeter))
        {
            block.popBack();
        }

        return block.trim();
    }

    bool String::isEmpty() const
    {
        return m_value.find_first_not_of(" \n\r\t") == std::string::npos;
    }

    bool String::isNaN() const
    {
        if (isEmpty())
        {
            return false;
        }

        return std::find_if(
                   m_value.begin(),
                   m_value.end(),
                   [](unsigned char c) { return !std::isdigit(c) && c != '-' && c != '.' && c != ','; }
               ) != m_value.end();
    }

    bool String::contains(const String& inValue) const
    {
        return m_value.find(inValue.toChar()) != std::string::npos;
    }

    bool String::contains(char inValue) const
    {
        return m_value.find(inValue) != std::string::npos;
    }

    bool String::startsWith(const String& inValue) const
    {
        const std::size_t prefix = inValue.size();

        if (prefix == 0 || prefix > m_value.size())
        {
            return false;
        }

        return m_value.compare(0, prefix, inValue.toStandard()) == 0;
    }

    bool String::startsWith(char inValue) const
    {
        return !m_value.empty() && m_value.front() == inValue;
    }

    bool String::endsWith(const String& inValue) const
    {
        const std::size_t suffix = inValue.size();

        if (suffix == 0 || suffix > m_value.size())
        {
            return false;
        }

        return m_value.compare(m_value.size() - suffix, suffix, inValue.toStandard()) == 0;
    }

    bool String::endsWith(char inValue) const
    {
        return !m_value.empty() && m_value.back() == inValue;
    }

    String String::toUpper() const
    {
        std::string result = m_value;

        std::transform(result.begin(), result.end(), result.begin(), ::toupper);

        return result;
    }

    String String::toLower() const
    {
        std::string result = m_value;

        std::transform(result.begin(), result.end(), result.begin(), ::tolower);

        return result;
    }

    String String::substr(std::size_t inStart, std::size_t inEnd) const
    {
        return m_value.substr(inStart, inEnd);
    }

    std::size_t String::firstOf(char inValue, std::size_t inLocation) const
    {
        return m_value.find_first_of(inValue, inLocation);
    }

    std::size_t String::firstOf(const String& inValue, std::size_t inLocation) const
    {
        return m_value.find_first_of(inValue.toStandard(), inLocation);
    }

    std::size_t String::lastOf(char inValue, std::size_t inLocation) const
    {
        return m_value.find_last_of(inValue, inLocation);
    }

    std::size_t String::lastOf(const String& inValue, std::size_t inLocation) const
    {
        return m_value.find_last_of(inValue.toStandard(), inLocation);
    }

    String String::filter(char inValue) const
    {
        return filter(String(1, inValue));
    }

    String String::filter(const String& inValue) const
    {
        if (size() == 0 || inValue.size() == 0)
        {
            return *this;
        }

        String result = "";

        for (const String& block : split(inValue))
        {
            result.append(block);
        }

        return result;
    }

    std::size_t String::find(char inValue) const
    {
        return find(String(1, inValue));
    }

    std::size_t String::find(const String& inValue) const
    {
        return m_value.find(inValue.toStandard());
    }

    String String::getBetween(char inOpening, char inClosing) const
    {
        const std::size_t start = firstOf(inOpening) + 1;
        const std::size_t end   = lastOf(inClosing);

        return substr(start, end - start).trim();
    }

    String String::getBetween(const String& inOpening, const String& inClosing) const
    {
        const std::size_t openPos = find(inOpening);

        if (openPos == std::string::npos)
        {
            return "";
        }

        const std::size_t start = openPos + inOpening.size();
        const std::size_t end   = m_value.rfind(inClosing.toStandard());

        if (end == std::string::npos || end <= start)
        {
            return "";
        }

        return substr(start, end - start).trim();
    }

    String String::trim() const
    {
        const std::size_t start = m_value.find_first_not_of(" \n\r\t");

        if (start == std::string::npos)
        {
            return "";
        }

        const std::size_t end = m_value.find_last_not_of(" \n\r\t");

        if (start == 0 && end + 1 == m_value.size())
        {
            return *this;
        }

        return substr(start, end - start + 1);
    }

    std::size_t String::size() const
    {
        return m_value.size();
    }

    bool String::toBool() const
    {
        return equals("true") || equals("1");
    }

    const std::string& String::toStandard() const
    {
        return m_value;
    }

    const char* String::toChar() const
    {
        return m_value.c_str();
    }

    int String::compare(const String& inValue) const
    {
        return std::strcmp(toChar(), inValue.toChar());
    }

    std::vector<char32_t> String::toUnicode() const
    {
        std::vector<char32_t> result;

        for (size_t i = 0; i < size();)
        {
            if (at(i) == '&' && i + 3 < size() && at(i + 1) == '#')
            {
                size_t j      = i + 2;
                bool   bIsHex = false;

                if (j < size() && (at(j) == 'x' || at(j) == 'X'))
                {
                    bIsHex = true;

                    j++;
                }

                size_t start = j;

                while (j < size() && at(j) != ';')
                {
                    j++;
                }

                if (j < size() && at(j) == ';')
                {
                    try
                    {
                        std::string num       = toStandard().substr(start, j - start);
                        char32_t    codepoint = (char32_t)std::stoul(num, nullptr, bIsHex ? 16 : 10);

                        result.push_back(codepoint);

                        i = j + 1;

                        continue;
                    }
                    catch (...)
                    {
                        // fallthrough to UTF-8 decode
                    }
                }
            }

            unsigned char raw   = (unsigned char)at(i);
            char32_t      code  = 0;
            size_t        extra = 0;

            const bool bAscii = static_cast<bool>(raw <= 0x7F);

            if (bAscii)
            {
                code  = raw;
                extra = 0;
            }

            const bool bTwoByte = !bAscii && ((raw & 0xE0) == 0xC0);

            if (bTwoByte)
            {
                code  = raw & 0x1F;
                extra = 1;
            }

            const bool bThreeByte = !bAscii && !bTwoByte && ((raw & 0xF0) == 0xE0);

            if (bThreeByte)
            {
                code  = raw & 0x0F;
                extra = 2;
            }

            const bool bFourByte = !bAscii && !bTwoByte && !bThreeByte && ((raw & 0xF8) == 0xF0);

            if (bFourByte)
            {
                code  = raw & 0x07;
                extra = 3;
            }

            if (!bAscii && !bTwoByte && !bThreeByte && !bFourByte)
            {
                i++;

                continue;
            }

            if (i + extra >= size())
            {
                break;
            }

            for (size_t k = 1; k <= extra; k++)
            {
                code <<= 6;
                code |= (at(i + k) & 0x3F);
            }

            result.push_back(code);

            i += extra + 1;
        }

        return result;
    }

    char String::at(std::size_t inIndex) const
    {
        return m_value.at(inIndex);
    }

    std::string::iterator String::begin()
    {
        return m_value.begin();
    }

    std::string::const_iterator String::begin() const
    {
        return m_value.begin();
    }

    std::string::const_iterator String::cbegin()
    {
        return m_value.cbegin();
    }

    std::string::const_iterator String::cbegin() const
    {
        return m_value.cbegin();
    }

    std::string::iterator String::end()
    {
        return m_value.end();
    }

    std::string::const_iterator String::end() const
    {
        return m_value.end();
    }

    std::string::const_iterator String::cend()
    {
        return m_value.end();
    }

    std::string::const_iterator String::cend() const
    {
        return m_value.cend();
    }

    char& String::front()
    {
        return m_value.front();
    }

    const char& String::front() const
    {
        return m_value.front();
    }

    char& String::back()
    {
        return m_value.back();
    }

    const char& String::back() const
    {
        return m_value.back();
    }

    void String::append(const String& inValue)
    {
        m_value.append(inValue.toChar());
    }

    void String::append(char inValue)
    {
        m_value.push_back(inValue);
    }

    void String::erase(char inValue)
    {
        m_value.erase(std::remove(m_value.begin(), m_value.end(), inValue), m_value.cend());
    }

    void String::erase(std::string::const_iterator inStart, std::string::const_iterator inEnd)
    {
        m_value.erase(inStart, inEnd);
    }

    void String::erase(std::uint32_t inStart, std::uint32_t inEnd)
    {
        m_value.erase(inStart, inEnd);
    }

    void String::popFront()
    {
        if (size() == 0)
        {
            return;
        }

        erase(0, 1);
    }

    void String::popBack()
    {
        if (size() == 0)
        {
            return;
        }

        m_value.pop_back();
    }
}
