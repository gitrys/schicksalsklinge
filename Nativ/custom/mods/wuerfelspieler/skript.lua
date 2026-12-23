-- Eigenes Ereignis in Thorwal. Was in "speicher" steht, landet mit im Spielstand.
local THORWAL = 1
local EINSATZ = 50   -- in Hellern, also 5 Silberstücke

local function heute(o)
  return o.jahr * 10000 + o.monat * 100 + o.tag
end

bei("stadt_schritt", function()
  local o = ort()
  if o.stadt ~= THORWAL or o.stunde < 8 or o.stunde >= 20 then return end
  if speicher.zuletzt == heute(o) then return end          -- höchstens einmal am Tag

  -- Beim ersten Mal kommt er nach drei Schritten, danach etwa bei jedem 20. Schritt.
  if not speicher.zuletzt then
    speicher.schritte = (speicher.schritte or 0) + 1
    if speicher.schritte < 3 then return end
  elseif wuerfel(20) > 1 then
    return
  end

  local gruss = "Ein alter Seemann winkt euch heran."
  if speicher.zuletzt then
    gruss = "Der alte Seemann erkennt euch wieder. Bisher habt ihr " .. (speicher.siege or 0) .. " mal gewonnen."
  end
  speicher.zuletzt = heute(o)

  if geld() < EINSATZ then
    zeige(gruss .. "\nAls er eure leeren Beutel sieht, winkt er ab.")
    return
  end
  if not frage(gruss .. "\n\"Würfeln wir um fünf Silberstücke?\"") then
    zeige("\"Dann eben nicht, ihr Landratten!\"")
    return
  end

  local ihr = wuerfel(6) + wuerfel(6)
  local er = wuerfel(6) + wuerfel(6)
  local text = "Ihr würfelt " .. ihr .. ", der Seemann " .. er .. ".\n"
  if ihr > er then
    gib_geld(EINSATZ)
    speicher.siege = (speicher.siege or 0) + 1
    zeige(text .. "Murrend zahlt er euch fünf Silberstücke.")
  elseif ihr < er then
    gib_geld(-EINSATZ)
    zeige(text .. "Lachend streicht er euer Silber ein.")
  else
    zeige(text .. "Unentschieden! Jeder behält sein Silber.")
  end
end)
