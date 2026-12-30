// Files that survive a crash: written beside the old one, checked, then moved over it. The last good ones are kept.
#pragma once
#include <string>
namespace base {
bool ReadFile(const std::string& path, std::string* out);
bool SaveSafely(const std::string& path, const std::string& text, std::string* why);
// The newest that is whole: path, then path.1, path.2, path.3. *from says which one it was.
bool LoadSafely(const std::string& path, std::string* text, std::string* from);
}
