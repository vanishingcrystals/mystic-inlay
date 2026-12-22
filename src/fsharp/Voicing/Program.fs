/// MYSTIC INLAY -- voice leading (F#). Finds, by dynamic programming over the whole loop, the four-part voicing of every bar
/// that moves least, avoids parallel fifths and octaves, keeps its ninths open, and joins its own beginning. Writes cueN.pad.txt.
open System.IO
let dir = Path.GetFullPath(Path.Combine(System.AppContext.BaseDirectory, "../../../../../../build/score"))
let voicings (root: int) (iv: int list) =
    let pcs = (root :: (iv |> List.map (fun i -> (root + i) % 12))) |> List.distinct
    let notes = [ for m in 50 .. 74 do if List.contains (m % 12) pcs then yield m ]
    let covers (v: int[]) = pcs |> List.truncate 4 |> List.forall (fun p -> v |> Array.exists (fun m -> m % 12 = p))
    let all =
        [ for a in notes do
            for b in notes do
                if b > a + 2 then
                    for c in notes do
                        if c > b + 2 then
                            for d in notes do
                                if d > c + 1 && d - a <= 19 && covers [| a; b; c; d |] then yield [| a; b; c; d |] ]
    if all.IsEmpty then [ [| 53; 57; 60; 65 |] ] else all
let shape (v: int[]) = (if v.[1] - v.[0] < 4 then 3.0 else 0.0) + abs (float (Array.sum v) / 4.0 - 61.0) * 0.55
let motion (p: int[]) (q: int[]) =
    let move = Array.fold2 (fun s a b -> s + (let d = abs (a - b) in if d > 4 then float d * 1.8 else float d)) 0.0 p q
    let mutable parallel = 0.0
    for i in 0 .. 2 do
        for j in i + 1 .. 3 do
            let d0, d1 = (p.[j] - p.[i]) % 12, (q.[j] - q.[i]) % 12
            if p.[i] <> q.[i] && d0 = d1 && (d0 = 0 || d0 = 7) then parallel <- parallel + 5.0
    move + parallel
[<EntryPoint>]
let main _ =
    for file in Directory.GetFiles(dir, "cue*.chords") do
        let lines = File.ReadAllLines file |> Array.map (fun l -> l.Split ' ' |> Array.map int)
        let meter = lines.[0].[1]
        let bars = lines.[1..] |> Array.map (fun c -> voicings c.[0] (List.ofArray c.[1..]) |> Array.ofList)
        // Viterbi, once round the loop from each of the best openings
        let run (start: int[]) =
            let mutable cost = [| for v in bars.[0] -> if v = start then 0.0 else infinity |]
            let mutable back : int[] list = []
            for b in 1 .. bars.Length - 1 do
                let step = bars.[b] |> Array.map (fun v -> let k = [| for i in 0 .. bars.[b - 1].Length - 1 -> cost.[i] + motion bars.[b - 1].[i] v |] in let i = Array.findIndex ((=) (Array.min k)) k in i, k.[i] + shape v)
                back <- (Array.map fst step) :: back; cost <- Array.map snd step
            let total = Array.mapi (fun i c -> c + motion bars.[bars.Length - 1].[i] start) cost
            let last = Array.findIndex ((=) (Array.min total)) total
            let path = List.fold (fun (acc: int list) (b: int[]) -> b.[acc.Head] :: acc) [ last ] back
            Array.min total, path |> List.mapi (fun b i -> bars.[b].[i])
        let _, best = bars.[0] |> Array.sortBy shape |> Array.truncate 6 |> Array.map run |> Array.minBy fst
        // hold common tones across the bar line instead of striking them again
        let out = ResizeArray<string>()
        for voice in 0 .. 3 do
            let mutable b = 0
            while b < best.Length do
                let n = best.[b].[voice]
                let mutable e = b + 1
                while e < best.Length && e - b < 4 && best.[e].[voice] = n do e <- e + 1
                out.Add(sprintf "%.4f %.4f %d %.3f" (float (b * meter)) (float ((e - b) * meter)) n 0.7); b <- e
        File.WriteAllLines(Path.ChangeExtension(file, null) + ".pad.txt", out)
        printfn "%s: %A ... %A" (Path.GetFileName file) best.Head (List.last best)
    0
