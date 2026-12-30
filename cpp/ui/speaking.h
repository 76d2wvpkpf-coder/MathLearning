#pragma once
#include <QString>

class QWidget;

namespace app {

/// O botão «Falar»: um altifalante ao lado de cada texto e fórmula.
void installSpeaking(const QString& language);
void setSpeakingLanguage(const QString& language);

/// Há uma voz natural neste sistema?
bool canSpeak();
/// Lê o HTML (com fórmulas entre $…$); se já estiver a ler o mesmo, cala-se.
void speak(const QString& html, QWidget* from);
/// Lê uma frase já pronta.
void speakSentence(const QString& sentence, QWidget* from);
void stopSpeaking();
QString speakingLanguage();

}  // namespace app
