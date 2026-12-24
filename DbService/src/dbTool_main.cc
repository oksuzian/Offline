
#include "Offline/DbService/inc/DbTool.hh"
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
  std::vector<std::string> words;
  for (size_t i = 1; i < size_t(argc); ++i) {
    // std::cout << argv[i] <<std::endl;
    words.emplace_back(argv[i]);
  }

  mu2e::DbTool tool;
  int rc;
  rc = tool.setArgs(words);
  if (rc != 0) return rc;
  rc = tool.init();
  if (rc != 0) return rc;
  // print the result also when the command fails, since a command with
  // several steps may already have committed some of them
  try {
    rc = tool.run();
  } catch (...) {
    std::cout << tool.getResult() << std::flush;
    throw;
  }
  std::cout << tool.getResult();

  return rc;
}
