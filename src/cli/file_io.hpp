#include <string>
using namespace std;

namespace io {

std::string readFile(const std::string& path);
void writeFile(const std::string& path, const std::string& content);

}
