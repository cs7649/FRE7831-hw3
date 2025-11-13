#include <iostream>
#include <thread>
#include <string>
#include <map>
#include <vector>
#include <sstream>

using namespace std;

const string DataCollection = "web,wed,green,sun,moon,land,part,web,green";
vector<string> WordList;
map<string, int> ResultTable;

const int input_size = 9;
const int no_of_threads = 3;

class Parser {
public:
    void operator()(char delimiter) const
    {
        istringstream wordStream(DataCollection);
        string word;
        while (getline(wordStream, word, delimiter))
            WordList.push_back(word);
    }
};

class Counter {
public:
    void operator()(map<string, int>* pResultTable, int start) const
    {
        // Wait until WordList is populated
        while (WordList.size() < input_size) { std::this_thread::yield(); }
        for (int i = start; i < start + input_size / no_of_threads; ++i) {
            ++(*pResultTable)[WordList[i]];
        }
    }
};

class WordCounter {
private:
    map<string, int> ResultTables[no_of_threads];
public:
    void Map()
    {
        thread parser(Parser(), ',');
        parser.join();
    }
    void Reduce()
    {
        // Each thread works on its own ResultTables[i], so no mutex is needed
        thread counter1(Counter(), &ResultTables[0], 0);
        thread counter2(Counter(), &ResultTables[1], 3);
        thread counter3(Counter(), &ResultTables[2], 6);

        counter1.join();
        counter2.join();
        counter3.join();

        // Merge phase: single-threaded, so no mutex needed
        for (int i = 0; i < no_of_threads; ++i) {
            for (const auto& kv : ResultTables[i]) {
                // Accessing a key in a std::map with the[] operator (e.g., ResultTable[kv.first]) will:
                // Insert the key with a default - initialized value(for int, this is 0) if it does not already exist.
                // Then, it will add kv.second to that value.
                // So, if kv.first is not present, ResultTable[kv.first] becomes 0, and then 0 += kv.second is performed
                // This line is safe and will not crash, even if the key does not exist.
                ResultTable[kv.first] += kv.second;
            }
        }
    }
};

int main()
{
    WordCounter wordcounter;
    wordcounter.Map();
    wordcounter.Reduce();

    for (const auto& kv : ResultTable)
        cout << kv.first << "\t" << kv.second << endl;

    return 0;
}
/*
green   2
land    1
moon    1
part    1
sun     1
web     2
wed     1
Press any key to continue . . .
*/