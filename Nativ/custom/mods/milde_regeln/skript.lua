-- Zwei Hausregeln. Die Zahlen hier oben kannst du einfach ändern.
local SCHADEN = 0.5   -- 0.5 = halber Schaden, 1 = wie im Original
local LEICHTER = 3    -- um so viel leichter wird jede Talentprobe

-- Ein Held verliert Lebenspunkte. Mindestens einer geht immer verloren.
bei("held_schaden", function(held, schaden)
  return math.max(1, math.floor(schaden * SCHADEN))
end)

-- Ein Held würfelt eine Talentprobe. Kleiner Zuschlag = leichter.
bei("talentprobe", function(held, talent, zuschlag)
  return zuschlag - LEICHTER
end)
