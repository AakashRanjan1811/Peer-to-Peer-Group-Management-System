#include <bits/stdc++.h>
#include <thread>

using namespace std;

unordered_map<int,pair<thread,thread>> cliThrds;
bool shutdownTracker = false;