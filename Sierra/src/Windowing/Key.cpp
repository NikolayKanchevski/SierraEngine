//
// Created by Nikolay Kanchevski on 22.09.24.
//

#include "Key.h"

namespace Sierra
{

    Key KeyToAlternativeKey(const Key key)
    {
        switch (key)
        {
            case Key::LeftShift:    return Key::RightShift;
            case Key::RightShift:   return Key::LeftShift;
            case Key::LeftControl:  return Key::RightControl;
            case Key::RightControl: return Key::LeftControl;
            case Key::LeftAlt:      return Key::RightAlt;
            case Key::RightAlt:     return Key::LeftAlt;
            case Key::LeftSystem:   return Key::RightSystem;
            case Key::RightSystem:  return Key::LeftSystem;
            default:                break;
        }

        return Key::Unknown;
    }

    char KeyToCharacter(const Key key)
    {
        using enum Key;

        switch (key)
        {
            case A:                             return 'a';
            case B:                             return 'b';
            case C:                             return 'c';
            case D:                             return 'd';
            case E:                             return 'e';
            case F:                             return 'f';
            case G:                             return 'g';
            case H:                             return 'h';
            case I:                             return 'i';
            case J:                             return 'j';
            case K:                             return 'k';
            case L:                             return 'l';
            case M:                             return 'm';
            case N:                             return 'n';
            case O:                             return 'o';
            case P:                             return 'p';
            case Q:                             return 'q';
            case R:                             return 'r';
            case S:                             return 's';
            case T:                             return 't';
            case U:                             return 'u';
            case V:                             return 'v';
            case W:                             return 'w';
            case X:                             return 'x';
            case Y:                             return 'y';
            case Z:                             return 'z';
            case Number0:     
            case KeypadNumber0:                 return '0';
            case Number1:     
            case KeypadNumber1:                 return '1';
            case Number2:     
            case KeypadNumber2:                 return '2';
            case Number3:     
            case KeypadNumber3:                 return '3';
            case Number4:     
            case KeypadNumber4:                 return '4';
            case Number5:     
            case KeypadNumber5:                 return '5';
            case Number6:     
            case KeypadNumber6:                 return '6';
            case Number7:     
            case KeypadNumber7:                 return '7';
            case Number8:     
            case KeypadNumber8:                 return '8';
            case Number9:     
            case KeypadNumber9:                 return '9';
            case Space:                         return ' ';
            case Minus:     
            case KeypadMinus:                   return '-';
            case Equal:     
            case KeypadEqual:                   return '=';
            case Comma:                         return ',';
            case Period:     
            case KeypadPeriod:                  return '.';
            case Apostrophe:                    return '\'';
            case Semicolon:                     return ';';
            case Slash:     
            case KeypadSlash:                   return '/';
            case Backslash:                     return '\\';
            case LeftBracket:                   return '(';
            case RightBracket:                  return ')';
            case Grave:                         return '`';
            case KeypadAsterisk:                return '*';
            case KeypadPlus:                    return '+';
            default:                            break;
        }

        return '\0';
    }

    std::string_view KeyToString(const Key key)
    {
        using enum Key;

        switch (key)
        {
            case Unknown:                       break;
            case A:                             return "A";
            case B:                             return "B";
            case C:                             return "C";
            case D:                             return "D";
            case E:                             return "E";
            case F:                             return "F";
            case G:                             return "G";
            case H:                             return "H";
            case I:                             return "I";
            case J:                             return "J";
            case K:                             return "K";
            case L:                             return "L";
            case M:                             return "M";
            case N:                             return "N";
            case O:                             return "O";
            case P:                             return "P";
            case Q:                             return "Q";
            case R:                             return "R";
            case S:                             return "S";
            case T:                             return "T";
            case U:                             return "U";
            case V:                             return "V";
            case W:                             return "W";
            case X:                             return "X";
            case Y:                             return "Y";
            case Z:                             return "Z";
            case Number0:                       return "Number 0";
            case Number1:                       return "Number 1";
            case Number2:                       return "Number 2";
            case Number3:                       return "Number 3";
            case Number4:                       return "Number 4";
            case Number5:                       return "Number 5";
            case Number6:                       return "Number 6";
            case Number7:                       return "Number 7";
            case Number8:                       return "Number 8";
            case Number9:                       return "Number 9";
            case Space:                         return "Space";
            case Escape:                        return "Escape";
            case Minus:                         return "Minus";
            case Equal:                         return "Equals";
            case Comma:                         return "Comma";
            case Period:                        return "Period";
            case Apostrophe:                    return "Apostrophe";
            case Semicolon:                     return "Semicolon";
            case Slash:                         return "Slash";
            case Backslash:                     return "Backslash";
            case LeftBracket:                   return "Left Bracket";
            case RightBracket:                  return "Right Bracket";
            case Grave:                         return "Grave";
            case World1:                        return "World 1";
            case World2:                        return "World 2";
            case Enter:                         return "Enter";
            case Backspace:                     return "Backspace";
            case Delete:                        return "Delete";
            case Tab:                           return "Tab";
            case CapsLock:                      return "CapsLock";
            case Insert:                        return "Insert";
            case Section:                       return "Section";
            case RightArrow:                    return "Right Arrow";
            case LeftArrow:                     return "Left Arrow";
            case DownArrow:                     return "Down Arrow";
            case UpArrow:                       return "Up Arrow";
            case PageUp:                        return "Page Up";
            case PageDown:                      return "Page Down";
            case Home:                          return "Home";
            case End:                           return "End";
            case ScrollLock:                    return "Scroll Lock";
            case NumpadLock:                    return "Numpad Lock";
            case PrintScreen:                   return "Print Screen";
            case Pause:                         return "Pause";
            case F1:                            return "F1";
            case F2:                            return "F2";
            case F3:                            return "F3";
            case F4:                            return "F4";
            case F5:                            return "F5";
            case F6:                            return "F6";
            case F7:                            return "F7";
            case F8:                            return "F8";
            case F9:                            return "F9";
            case F10:                           return "F10";
            case F11:                           return "F11";
            case F12:                           return "F12";
            case F13:                           return "F13";
            case F14:                           return "F14";
            case F15:                           return "F15";
            case F16:                           return "F16";
            case F17:                           return "F17";
            case F18:                           return "F18";
            case F19:                           return "F19";
            case F20:                           return "F20";
            case F21:                           return "F21";
            case F22:                           return "F22";
            case F23:                           return "F23";
            case F24:                           return "F24";
            case F25:                           return "F25";
            case KeypadNumber0:                 return "Keypad Number 0";
            case KeypadNumber1:                 return "Keypad Number 1";
            case KeypadNumber2:                 return "Keypad Number 2";
            case KeypadNumber3:                 return "Keypad Number 3";
            case KeypadNumber4:                 return "Keypad Number 4";
            case KeypadNumber5:                 return "Keypad Number 5";
            case KeypadNumber6:                 return "Keypad Number 6";
            case KeypadNumber7:                 return "Keypad Number 7";
            case KeypadNumber8:                 return "Keypad Number 8";
            case KeypadNumber9:                 return "Keypad Number 9";
            case KeypadPeriod:                  return "Keypad Decimal";
            case KeypadSlash:                   return "Keypad Divide";
            case KeypadAsterisk:                return "Keypad Multiply";
            case KeypadMinus:                   return "Keypad Subtract";
            case KeypadPlus:                    return "Keypad Add";
            case KeypadEnter:                   return "Keypad Enter";
            case KeypadEqual:                  return "Keypad Equals";
            case LeftShift:                     return "Shift";
            case RightShift:                    return "Right Shift";
            case LeftControl:                   return "Control";
            case RightControl:                  return "Right Control";
            case Function:                      return "Function";
            case Menu:                          return "Menu";
            #if SR_PLATFORM_WINDOWS
                case LeftWindows:               return "Windows";
                case RightWindows:              return "Right Windows";
                case LeftAlt:                   return "Alt";
                case RightAlt:                  return "Right Alt";
            #elif SR_PLATFORM_macOS
                case LeftCommand:               return "Command";
                case RightCommand:              return "Right Command";
                case LeftOption:                return "Option";
                case RightOption:               return "Right Option";
            #else
                case LeftSystem:                return "System";
                case RightSystem:               return "Right System";
                case LeftAlt:                   return "Alt";
                case RightAlt:                  return "Right Alt";
            #endif
        }

        return "Unknown";
    }

    std::string KeyCombinationToString(const std::span<const Key> keys)
    {
        constexpr std::string_view SEPARATOR = " + ";

        std::string string = { };
        for (const Key key : keys)
        {
            string += KeyToString(key);
            string += SEPARATOR;
        }

        if (!string.empty()) string.resize(string.size() - SEPARATOR.size());
        return string;
    }


}