#ifndef AUTOMATON_H
#define AUTOMATON_H

#include <QList>
#include <QMap>
#include <QSet>
#include <QString>

class State
{
public:
    explicit State(int id = -1, bool isEntry = false, bool isExit = false);
    
    int getId() const { return m_id; }
    bool isEntry() const { return m_isEntry; }
    bool isExit() const { return m_isExit; }
    
    bool operator==(const State& other) const;

private:
    int m_id;
    bool m_isEntry;
    bool m_isExit;
};

size_t qHash(const State &key, size_t seed = 0);

class Transition
{
public:
    Transition(const State& initialState, const State& lastState, QChar value);
    
    State getInitialState() const { return m_initialState; }
    State getLastState() const { return m_lastState; }
    QChar getValue() const { return m_value; }
    
    bool operator==(const Transition& other) const;

private:
    State m_initialState;
    State m_lastState;
    QChar m_value;
};

size_t qHash(const Transition &key, size_t seed = 0);

class Automaton
{
public:
    Automaton(const QList<State>& states, const QList<Transition>& transitions);
    Automaton(const QList<State>& states, const QList<Transition>& transitions, const QList<QChar>& alphabet);
    
    void displayAlphabet() const;
    void displayTransitions() const;
    
    int outState(int initialState, QChar value) const;
    QList<int> outStates(const QList<int>& initialState, QChar value) const;
    
    bool inAlphabet(const QString& word) const;
    bool isRecognized(const QString& word) const;
    
    static Automaton intersection(const Automaton& a, const Automaton& b);
    static Automaton unionAutomaton(const Automaton& a, const Automaton& b);

private:
    struct IntersecState {
        State autoAState;
        State autoBState;
        bool isEntry;
        bool isExit;
        int id;
    };
    
    QMap<int, State> m_states;
    QMap<int, State> m_entryStates;
    QMap<int, State> m_exitStates;
    QList<Transition> m_transitions;
    QList<QChar> m_alphabet;
    
    static State fromIntersecState(const IntersecState& intersecState, int id);
};

#endif // AUTOMATON_H
