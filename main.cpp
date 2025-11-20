#include <QCoreApplication>
#include "Automaton.h"
#include "qdebug.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    
    // Create first automaton
    Automaton a(
        {
            State(0, true, false),
            State(1, false, true)
        },
        {
            Transition(State(0, true, false), State(1, false, true), 'a'),
            Transition(State(1, false, true), State(0, true, false), 'b')
        },
        { 'a', 'b' }
    );
    
    // Create second automaton
    Automaton b(
        {
            State(0, true, false),
            State(1, false, true)
        },
        {
            Transition(State(0, true, false), State(1, false, true), 'x'),
            Transition(State(1, false, true), State(0, true, false), 'y')
        },
        { 'x', 'y' }
    );
    
    // Perform union
    Automaton unionAutomaton = Automaton::unionAutomaton(a, b);
    
    unionAutomaton.displayAlphabet();
    unionAutomaton.displayTransitions();
    
    // Test word recognition
    QString testWord = "ab";
    qDebug() << "Word" << testWord << "is recognized by automaton A:" << a.isRecognized(testWord);
    
    return 0;
}
