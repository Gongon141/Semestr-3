#include "TestRunner.h"

#include "Console.h"

#include <sstream>

using namespace std;

namespace {

string execute(TestRunner& test, const string& structure, const string& commands) {
    istringstream input(commands);
    ostringstream output;
    ASSERT(runConsole(structure, input, output));
    return output.str();
}

void testArray(TestRunner& test) {
    EXPECT(execute(test, "array", "\nget 0\npush A\ninsert 0 B\nset 1 C\nget 0\nget 1\nsize\n"
                           "remove 0\nprint\nset 0abc D\nget\nunknown 0\nexit\nget 0\n")
          == "ERROR\nOK\nOK\nOK\nB\nC\n2\nOK\n[ C ]\nERROR\nERROR\nERROR\n");
}

void testLists(TestRunner& test) {
    const string commands =
        "pushfront B\npushback D\nbefore B A\nafter B C\nremoveafter B\n"
        "removebefore B\nget 0\ncontains D\ncontains X\nremove D\n"
        "pushback E\npopfront\npopback\nget 0\npushback Z\nprint\nreverse\n"
        "before Z\npushback V W\nremove\nunknown K\nhelp\n";
    for (const string type : {"slist", "dlist"}) {
        string output = execute(test, type, commands);
        EXPECT(output.find("OK\nB\nYES\nNO\nOK\nOK\nOK\nOK\nERROR\nOK\n") != string::npos);
        EXPECT(output.find("ERROR\nERROR\nERROR\nERROR\n"
                          "pushfront value | pushback value") != string::npos);
    }
}

void testQueueAndStack(TestRunner& test) {
    const string commands = "push \"первый элемент\"\npush второй\npeek\npop\npop\npop\n";
    EXPECT(execute(test, "queue", commands) == "OK\nOK\nпервый элемент\nпервый элемент\nвторой\nERROR\n");
    EXPECT(execute(test, "stack", commands) == "OK\nOK\nвторой\nвторой\nпервый элемент\nERROR\n");
    EXPECT(execute(test, "stack", "push A\npop extra\npeek\nprint\nunknown\n")
          == "OK\nERROR\nA\nВершина -> A \nERROR\n");
}

void testTree(TestRunner& test) {
    EXPECT(execute(test, "tree", "insert A\nchildren A B C\nfull\ncontains B\nremove B\n"
                          "full\ncontains C\ncontains B\nunknown B\nremove\n")
          == "OK\nOK\nYES\nYES\nOK\nNO\nYES\nNO\nERROR\nERROR\n");
    EXPECT(execute(test, "tree", "print\n").find("пусто") != string::npos);
}

void testHashTables(TestRunner& test) {
    const string commands =
        "set A 10\nset A -5\nget A\nsize\nremove A\nget A\n"
        "set B x\nget B extra\nget\nunknown B\n";
    for (const string type : {"chains", "cuckoo"}) {
        EXPECT(execute(test, type, commands) ==
              "OK\nOK\n-5\n1\nOK\nNOT FOUND\nERROR\nERROR\nERROR\nERROR\n");
    }
}

void testLoadErrors(TestRunner& test) {
    EXPECT(execute(test, "stack", "push A\nload binary \"\"\nsave wrong any\n"
                           "load text .\npeek\n")
          == "OK\nERROR\nERROR\nERROR\nA\n");
    istringstream input;
    ostringstream output;
    EXPECT(!runConsole("unknown", input, output));
}

}

void runConsoleTests(TestRunner& test) {
    test.run("Console.Array", testArray);
    test.run("Console.Lists", testLists);
    test.run("Console.QueueAndStack", testQueueAndStack);
    test.run("Console.Tree", testTree);
    test.run("Console.HashTables", testHashTables);
    test.run("Console.LoadErrors", testLoadErrors);
}
