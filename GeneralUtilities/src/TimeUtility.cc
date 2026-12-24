#include "Offline/GeneralUtilities/inc/TimeUtility.hh"
#include <algorithm>
#include <cctype>
#include <iomanip>

using namespace mu2e;

int TimeUtility::parseTimeTZ(std::string const& stime, std::time_t& ttime) {

  ttime = 0;

  // must at least be a date
  if (stime.size() < 10) {
    return 1;
  }

  std::string ftime(24, ' ');
  std::string zero = "2000-01-01 00:00:00";
  // copy data and time part
  for (size_t ipt = 0; ipt < 19; ipt++) {
    if (ipt != 10) {
      if (ipt < stime.size()) {
        ftime[ipt] = stime[ipt];
      } else {
        ftime[ipt] = zero[ipt];
      }
    }
  }

  // skip ns if present
  size_t ipt = 19;
  if (stime.size() > ipt && stime[ipt] == '.') {
    // advance past ns
    ipt++;
    while (ipt < stime.size() && std::isdigit(stime[ipt]))
      ipt++;
  }

  // time zone offset, in seconds: Z, or sign and hh, hhmm or hh:mm
  std::string tz;
  if (stime.size() > ipt)
    tz = stime.substr(ipt);
  tz.erase(std::remove(tz.begin(), tz.end(), ' '), tz.end());
  int tzs = 0;
  if (!tz.empty() && tz != "Z") {
    if (tz.size() == 6 && tz[3] == ':')
      tz.erase(3, 1);
    if ((tz[0] != '-' && tz[0] != '+') || (tz.size() != 3 && tz.size() != 5) ||
        !std::all_of(tz.begin() + 1, tz.end(), [](unsigned char c) { return std::isdigit(c); })) {
      return 1;
    }
    tzs = std::stoi(tz.substr(1, 2)) * 3600;
    if (tz.size() == 5)
      tzs += std::stoi(tz.substr(3, 2)) * 60;
    if (tz[0] == '-')
      tzs = -tzs;
  }

  std::tm tt{}; // must initialize to zero
  std::istringstream ss(ftime);
  ss >> std::get_time(&tt, "%Y-%m-%d %H:%M:%S");
  if (ss.fail()) {
    return 1;
  }
  // these don't usually get set, but make sure they aren't used
  tt.tm_isdst = 0;
  tt.tm_gmtoff = 0;
  // here is the main point - interpret date-time as UTC,
  // convert to epoch time, then correct for explicit tz offset
  ttime = timegm(&tt) - tzs;

  return 0;
}

std::string TimeUtility::reformat1(const std::string& stime) {
    std::string result = stime;

    size_t dotPos = result.find('.');

    if (dotPos != std::string::npos) { // Found a decimal point
        size_t endPos = dotPos + 1;

        while (endPos < result.length() && std::isdigit(result[endPos])) {
            endPos++;
        }

        result.erase(dotPos, endPos - dotPos); // Remove the decimal part
    }
    result[10] = 'T';
    return result;
}
