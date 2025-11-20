#include "Automaton.h"
#include <QDebug>
#include <algorithm>

// Constructeur de State
State::State(int id, bool isEntry, bool isExit)
    : m_id(id), m_isEntry(isEntry), m_isExit(isExit)
{
}

// Opérateur d'égalité pour State
bool State::operator==(const State& other) const
{
    return m_id == other.m_id && m_isEntry == other.m_isEntry && m_isExit == other.m_isExit;
}

size_t qHash(const State &key, size_t seed)
{
    return qHash(key.getId(), seed) ^ key.isEntry() ^ key.isExit();
}

// Constructeur de Transition
Transition::Transition(const State& initialState, const State& lastState, QChar value)
    : m_initialState(initialState), m_lastState(lastState), m_value(value)
{
}

// Opérateur d'égalité pour Transition
bool Transition::operator==(const Transition& other) const
{
    return m_initialState == other.m_initialState &&
           m_lastState == other.m_lastState &&
           m_value == other.m_value;
}

size_t qHash(const Transition &key, size_t seed)
{
    return qHash(key.getInitialState(), seed) ^ qHash(key.getLastState(), seed) ^ qHash(key.getValue(), seed);
}

// Constructeur d'Automaton qui déduit l'alphabet des transitions
Automaton::Automaton(const QList<State>& states, const QList<Transition>& transitions)
    : m_transitions(transitions)
{
    // Parcours de tous les états pour les ajouter aux dictionnaires appropriés
    for (const State& state : states) {
        m_states.insert(state.getId(), state);

        // Vérification qu'un état ne peut pas être à la fois entry et exit
        if (state.isEntry() && state.isExit()) {
            qFatal("State cannot be both entry and exit");
        }

        // Ajout aux états d'entrée si applicable
        if (state.isEntry()) {
            m_entryStates.insert(state.getId(), state);
        }

        // Ajout aux états de sortie si applicable
        if (state.isExit()) {
            m_exitStates.insert(state.getId(), state);
        }
    }

    // Construction de l'alphabet à partir des valeurs des transitions
    for (const Transition& transition : transitions) {
        if (!m_alphabet.contains(transition.getValue())) {
            m_alphabet.append(transition.getValue());
        }
    }
}

// Constructeur d'Automaton avec alphabet explicite
Automaton::Automaton(const QList<State>& states, const QList<Transition>& transitions, const QList<QChar>& alphabet)
    : m_transitions(transitions), m_alphabet(alphabet)
{
    // Parcours de tous les états pour les ajouter aux dictionnaires appropriés
    for (const State& state : states) {
        m_states.insert(state.getId(), state);

        if (state.isEntry()) {
            m_entryStates.insert(state.getId(), state);
        }

        if (state.isExit()) {
            m_exitStates.insert(state.getId(), state);
        }
    }
}

// Affichage de l'alphabet de l'automate
void Automaton::displayAlphabet() const
{
    QStringList alphabetStrings;
    for (QChar c : m_alphabet) {
        alphabetStrings << QString("'%1'").arg(c);
    }
    qDebug() << "Alphabet: {" << alphabetStrings.join(", ") << "}";
}

// Affichage de toutes les transitions de l'automate
void Automaton::displayTransitions() const
{
    qDebug() << "Transitions:";
    for (const Transition& transition : m_transitions) {
        qDebug() << "(" << transition.getInitialState().getId()
        << ") --" << transition.getValue() << "--> ("
        << transition.getLastState().getId() << ")";
    }
}

// Trouve l'état suivant à partir d'un état initial et d'un caractère
int Automaton::outState(int initialState, QChar value) const
{
    // Recherche de la première transition correspondante
    for (const Transition& transition : m_transitions) {
        if (transition.getInitialState().getId() == initialState && transition.getValue() == value) {
            return transition.getLastState().getId();
        }
    }
    return -1; // Aucune transition trouvée
}

// Trouve tous les états suivants à partir d'une liste d'états initiaux et d'un caractère
QList<int> Automaton::outStates(const QList<int>& initialState, QChar value) const
{
    QList<int> outStates;

    // Parcours de toutes les transitions
    for (const Transition& transition : m_transitions) {
        // Vérifie si la transition part d'un état initial et a la bonne valeur
        if (initialState.contains(transition.getInitialState().getId()) && transition.getValue() == value) {
            int id = transition.getLastState().getId();
            // Évite les doublons
            if (!outStates.contains(id)) {
                outStates.append(id);
            }
        }
    }

    return outStates;
}

// Vérifie si tous les caractères d'un mot appartiennent à l'alphabet
bool Automaton::inAlphabet(const QString& word) const
{
    for (QChar c : word) {
        if (!m_alphabet.contains(c)) {
            return false;
        }
    }
    return true;
}

// Vérifie si un mot est reconnu par l'automate
bool Automaton::isRecognized(const QString& word) const
{
    // Vérification que le mot utilise uniquement l'alphabet
    if (!inAlphabet(word)) {
        return false;
    }

    // Commence par tous les états d'entrée
    QList<int> currentPosition = m_entryStates.keys();

    // Parcours de chaque caractère du mot
    for (QChar character : word) {
        // Obtention des états suivants
        currentPosition = outStates(currentPosition, character);

        // Si aucun état suivant, le mot n'est pas reconnu
        if (currentPosition.isEmpty()) {
            return false;
        }
    }

    // Vérifie si au moins un état final est un état de sortie
    for (int pos : currentPosition) {
        if (m_states.value(pos).isExit()) {
            return true;
        }
    }

    return false;
}

// Crée l'intersection de deux automates A et B
Automaton Automaton::intersection(const Automaton& a, const Automaton& b)
{
    QMap<int, IntersecState> intersectingStates;
    int id = 0;

    // L'alphabet de l'intersection est l'intersection des alphabets
    QList<QChar> alphabet;
    for (QChar c : a.m_alphabet) {
        if (b.m_alphabet.contains(c)) {
            alphabet.append(c);
        }
    }

    QList<Transition> transitions;
    QList<State> states;

    // Filtrage des transitions qui utilisent l'alphabet d'intersection
    QList<Transition> aIntersections;
    for (const Transition& t : a.m_transitions) {
        if (alphabet.contains(t.getValue())) {
            aIntersections.append(t);
        }
    }

    QList<Transition> bIntersections;
    for (const Transition& t : b.m_transitions) {
        if (alphabet.contains(t.getValue())) {
            bIntersections.append(t);
        }
    }

    // Création du produit cartésien des états de A et B
    for (const State& aState : a.m_states) {
        for (const State& bState : b.m_states) {
            IntersecState intersecState;
            intersecState.autoAState = aState;
            intersecState.autoBState = bState;
            // Un état est d'entrée si les deux états le sont
            intersecState.isEntry = aState.isEntry() && bState.isEntry();
            // Un état est de sortie si les deux états le sont
            intersecState.isExit = aState.isExit() && bState.isExit();
            intersecState.id = id;

            intersectingStates.insert(id, intersecState);
            states.append(fromIntersecState(intersecState, id));
            id++;
        }
    }

    // Construction des transitions de l'intersection
    for (int i = 0; i < intersectingStates.size() - 1; i++) {
        for (int j = i + 1; j < intersectingStates.size(); j++) {
            IntersecState currentState = intersectingStates[i];
            IntersecState comparedState = intersectingStates[j];

            // Recherche des transitions correspondantes dans A et B
            Transition aTransition(State(-1), State(-1), QChar());
            Transition bTransition(State(-1), State(-1), QChar());

            // Cherche une transition dans A entre les états correspondants
            for (const Transition& t : aIntersections) {
                if (t.getInitialState() == currentState.autoAState &&
                    t.getLastState() == comparedState.autoAState) {
                    aTransition = t;
                    break;
                }
            }

            // Cherche une transition dans B entre les états correspondants
            for (const Transition& t : bIntersections) {
                if (t.getInitialState() == currentState.autoBState &&
                    t.getLastState() == comparedState.autoBState) {
                    bTransition = t;
                    break;
                }
            }

            // Si les deux automates ont des transitions avec la même valeur
            if (aTransition.getInitialState().getId() != -1 &&
                bTransition.getInitialState().getId() != -1 &&
                aTransition.getValue() == bTransition.getValue()) {

                // Trouve les états dans la nouvelle automaton
                State initialState = states.first();
                State lastState = states.first();

                for (const State& s : states) {
                    if (s.getId() == i) initialState = s;
                    if (s.getId() == j) lastState = s;
                }

                // Ajoute la transition
                transitions.append(Transition(initialState, lastState, aTransition.getValue()));
            }

            // Vérification des transitions dans l'autre sens
            Transition reverseATransition(State(-1), State(-1), QChar());
            Transition reverseBTransition(State(-1), State(-1), QChar());

            for (const Transition& t : aIntersections) {
                if (t.getLastState() == currentState.autoAState &&
                    t.getInitialState() == comparedState.autoAState) {
                    reverseATransition = t;
                    break;
                }
            }

            for (const Transition& t : bIntersections) {
                if (t.getLastState() == currentState.autoBState &&
                    t.getInitialState() == comparedState.autoBState) {
                    reverseBTransition = t;
                    break;
                }
            }

            // Si les deux automates ont des transitions inverses avec la même valeur
            if (reverseATransition.getInitialState().getId() != -1 &&
                reverseBTransition.getInitialState().getId() != -1 &&
                reverseATransition.getValue() == reverseBTransition.getValue()) {

                State reverseInitialState = states.first();
                State reverseLastState = states.first();

                for (const State& s : states) {
                    if (s.getId() == j) reverseInitialState = s;
                    if (s.getId() == i) reverseLastState = s;
                }

                transitions.append(Transition(reverseInitialState, reverseLastState, reverseATransition.getValue()));
            }
        }
    }

    // Filtrage des états qui n'ont aucune transition
    QList<State> finalStates;
    for (const State& state : states) {
        bool hasTransition = false;
        for (const Transition& transition : transitions) {
            if (transition.getInitialState() == state || transition.getLastState() == state) {
                hasTransition = true;
                break;
            }
        }
        if (hasTransition) {
            finalStates.append(state);
        }
    }

    return Automaton(finalStates, transitions, alphabet);
}

// Crée l'union de deux automates A et B
Automaton Automaton::unionAutomaton(const Automaton& a, const Automaton& b)
{
    QMap<int, IntersecState> intersectingStates;
    int id = 0;

    // L'alphabet de l'union est l'union des alphabets
    QSet<QChar> alphabetSet;
    for (QChar c : a.m_alphabet) alphabetSet.insert(c);
    for (QChar c : b.m_alphabet) alphabetSet.insert(c);
    QList<QChar> alphabet = alphabetSet.values();

    QSet<Transition> transitions;
    QList<State> states;

    // Création du produit cartésien des états de A et B
    for (const State& aState : a.m_states) {
        for (const State& bState : b.m_states) {
            IntersecState intersecState;
            intersecState.id = id;
            intersecState.autoAState = aState;
            intersecState.autoBState = bState;
            // Un état est d'entrée si au moins un des deux états l'est
            intersecState.isEntry = aState.isEntry() || bState.isEntry();
            // Un état est de sortie si au moins un des deux états l'est
            intersecState.isExit = aState.isExit() || bState.isExit();

            intersectingStates.insert(id, intersecState);
            states.append(fromIntersecState(intersecState, id));
            id++;
        }
    }

    // Fonction lambda pour ajouter les transitions appropriées
    auto addTransition = [&](const IntersecState& currentState, const IntersecState& comparedState) {
        State initialState = states.first();
        State lastState = states.first();

        // Trouve les états correspondants dans la nouvelle automaton
        for (const State& s : states) {
            if (s.getId() == currentState.id) initialState = s;
            if (s.getId() == comparedState.id) lastState = s;
        }

        // Ajoute les transitions de A si elles existent
        if (currentState.autoAState.getId() != comparedState.autoAState.getId()) {
            for (const Transition& aTransition : a.m_transitions) {
                if (aTransition.getInitialState() == currentState.autoAState &&
                    aTransition.getLastState() == comparedState.autoAState) {
                    transitions.insert(Transition(initialState, lastState, aTransition.getValue()));
                }
            }
        }

        // Ajoute les transitions de B si elles existent
        if (currentState.autoBState.getId() != comparedState.autoBState.getId()) {
            for (const Transition& bTransition : b.m_transitions) {
                if (bTransition.getInitialState() == currentState.autoBState &&
                    bTransition.getLastState() == comparedState.autoBState) {
                    transitions.insert(Transition(initialState, lastState, bTransition.getValue()));
                }
            }
        }
    };

    // Parcours de toutes les paires d'états pour construire les transitions
    for (int i = 0; i < intersectingStates.size() - 1; i++) {
        for (int j = i + 1; j < intersectingStates.size(); j++) {
            addTransition(intersectingStates[i], intersectingStates[j]);
        }
    }

    return Automaton(states, transitions.values(), alphabet);
}

// Convertit un IntersecState en State normal
State Automaton::fromIntersecState(const IntersecState& intersecState, int id)
{
    return State(id, intersecState.isEntry, intersecState.isExit);
}
