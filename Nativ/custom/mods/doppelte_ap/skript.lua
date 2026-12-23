-- Wird jedes Mal aufgerufen, wenn ein Held Abenteuerpunkte bekommt.
-- Die Zahl, die hier zurückgegeben wird, gilt.
bei("abenteuerpunkte", function(held, punkte)
  return punkte * 2
end)
