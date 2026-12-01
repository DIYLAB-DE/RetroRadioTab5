#ifndef KNOB_GLIDE_H
#define KNOB_GLIDE_H

#include <stdint.h>

/** @brief Führt die Markierung des Lautstärkeknopfs stufenlos an eine Lautstärke heran, die sich ohne Finger um wenige Stufen geändert hat: durch den Drehgeber einer Bedieneinheit, den Bluetooth-Kopfhörer oder die Weboberfläche. Ohne sie spränge die Markierung je Stufe um 36 Grad. Die Bewegung ist gedämpft wie die eines schweren Knopfs: sanftes Anfahren, sanftes Auslaufen. Frei von Hardware und Ansicht, Radio und SD-Player führen je ein Objekt. */
class KnobGlide
{
public:
    static constexpr float DegreesPerStep = 36.0f; ///< Winkel der Markierung je Lautstärkestufe
    static constexpr int MaxSteps = 20;            ///< Bis zu dieser Änderung gleitet die Markierung, größere Sprünge stellt sie sofort, damit sie nicht mehrfach um den Knopf läuft
    static constexpr float SmoothTime = 0.16f;     ///< Zeitmaß der gedämpften Bewegung in Sekunden: Eine Rastung von 72 Grad ist nach rund 0,3 s zu neun Zehnteln gelaufen
    static constexpr float RestGap = 0.75f;        ///< Ab diesem Restweg in Grad steht die Markierung am Ziel, kleinere Schritte sähe niemand
    static constexpr float RestSpeed = 30.0f;      ///< Dazu muss sie langsamer sein als diese Grad je Sekunde, sonst liefe sie über das Ziel
    static constexpr uint32_t FrameMs = 20;        ///< Kürzester Abstand zweier Schritte, begrenzt das Neuzeichnen des Knopfs
    static constexpr uint32_t MaxElapsedMs = 60;   ///< Längste angerechnete Zeit je Schritt, nach einer Pause der Ansicht springt die Markierung nicht

    /** @brief Meldet eine geänderte Lautstärke. @param from Bisherige Stufe. @param to Neue Stufe. @param allowed false, wenn die Markierung sofort stehen soll, etwa beim ersten Zustand oder mit dem Finger am Knopf. Eine gleiche Stufe ändert nichts. */
    void change(int from, int to, bool allowed)
    {
        if (from == to)
            return;
        const int steps = to > from ? to - from : from - to;
        m_active = allowed && steps <= MaxSteps;
    }

    /** @brief Beendet das Gleiten, der Aufrufer stellt die Markierung dann selbst. */
    void stop()
    {
        m_active = false;
        m_velocity = 0;
    }

    /** @brief Meldet, ob die Markierung noch unterwegs ist. */
    bool active() const
    {
        return m_active;
    }

    /** @brief Bewegt die Markierung einen Schritt zum Ziel. In jedem Durchlauf der Ansicht aufrufen. @param degrees Winkel der Markierung, wird fortgeschrieben und am Ziel genau auf volume * DegreesPerStep gesetzt. @param volume Stufe, zu der sie läuft. @param now Monotone Zeit in ms. @return true, wenn sich degrees geändert hat und der Knopf neu zu zeichnen ist. */
    bool advance(float &degrees, int volume, uint32_t now)
    {
        if (!m_active)
        {
            m_at = now;
            m_velocity = 0;
            return false;
        }
        const uint32_t elapsed = now - m_at;
        if (elapsed < FrameMs)
            return false;
        m_at = now;
        // Kritisch gedämpfte Feder in geschlossener Form: Die Markierung fährt sanft an, läuft sanft aus und schwingt nicht über. Die Geschwindigkeit bleibt zwischen zwei Rastungen erhalten, fortlaufendes Drehen ergibt so eine Bewegung statt einzelner Sätze. Die Näherung der Exponentialfunktion bleibt für jeden Zeitschritt stabil.
        const float target = volume * DegreesPerStep, seconds = (elapsed > MaxElapsedMs ? MaxElapsedMs : elapsed) / 1000.0f;
        const float omega = 2.0f / SmoothTime, x = omega * seconds, decay = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
        const float offset = degrees - target, push = (m_velocity + omega * offset) * seconds;
        float next = target + (offset + push) * decay;
        m_velocity = (m_velocity - omega * push) * decay;
        const float rest = target - next, speed = m_velocity < 0 ? -m_velocity : m_velocity;
        // Am Ziel, oder der Schritt liefe darüber hinaus: Die Markierung steht genau auf der Stufe.
        if (((rest < 0 ? -rest : rest) < RestGap && speed < RestSpeed) || (offset < 0) != (next - target < 0))
        {
            next = target;
            m_velocity = 0;
            m_active = false;
        }
        degrees = next;
        return true;
    }

private:
    bool m_active = false; ///< Die Markierung ist unterwegs
    uint32_t m_at = 0;     ///< Zeit des letzten Schritts, ohne Gleiten die des letzten Aufrufs
    float m_velocity = 0;  ///< Geschwindigkeit der Markierung in Grad je Sekunde
};

#endif
