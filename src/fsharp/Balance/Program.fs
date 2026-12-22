/// MYSTIC INLAY -- the playtester (F#).
/// Plays every commissioned panel hundreds of times with an ordinary, distractible player and searches for the belt speed
/// at which that player spills the belt as often as the design asks. Writes symbian/inc/balancedata.h.
module Balance
open System
open System.IO
open System.Collections.Generic

[<Struct>] type Lattice = Tri | Sqr | Rnd
type Cell = (struct (int * int * int))
type Panel = { Index: int; Lattice: Lattice; Sectors: int; Name: string; Cells: Cell[]; Then: Cell[] }
type Shape = { Name: string; Cells: Cell[] }

let ints (s: string) = s.Split([| ' ' |], StringSplitOptions.RemoveEmptyEntries) |> Array.map int
let cells (a: int[]) = Array.init (a.Length / 3) (fun i -> struct (a.[3 * i], a.[3 * i + 1], a.[3 * i + 2]))
let root = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "../../../../../.."))

let loadPanels () =
    File.ReadAllLines(Path.Combine(root, "build/panels.txt")) |> Array.chunkBySize 2
    |> Array.map (fun l -> let h = l.[0].Split([| ' ' |], 7) in int h.[1], int h.[2], (match h.[3] with "TRI" -> Tri | "SQR" -> Sqr | _ -> Rnd), int h.[4], h.[6], cells (ints l.[1]))
    |> Array.groupBy (fun (i, _, _, _, _, _) -> i)
    |> Array.map (fun (i, g) -> let (_, _, lat, n, name, c0) = g.[0] in let (_, _, _, _, _, c1) = g.[1] in { Index = i; Lattice = lat; Sectors = n; Name = name; Cells = c0; Then = c1 })
let loadShapes () =
    File.ReadAllLines(Path.Combine(root, "build/shapes.txt")) |> Array.map (fun l -> let h = l.Split([| ' ' |], 4) in int h.[0], { Name = h.[1]; Cells = cells (ints h.[3]) })
    |> Array.groupBy fst |> Array.map (fun (_, g) -> Array.map snd g)

let neighbours lat n (struct (a, b, k)) : Cell list =
    match lat with
    | Tri -> let s = if k = 1 then 1 else -1 in [ struct (a, b, 1 - k); struct (a + s, b, 1 - k); struct (a, b + s, 1 - k) ]
    | Sqr -> [ struct (a + 1, b, 0); struct (a - 1, b, 0); struct (a, b + 1, 0); struct (a, b - 1, 0) ]
    | Rnd -> [ struct ((a + 1) % n, b, 0); struct ((a + n - 1) % n, b, 0); struct (a, b + 1, 0); struct (a, b - 1, 0) ]
/// all distinct orientations of a stone, normalised so the first cell of each is a possible anchor
let orientations lat (s: Shape) : Cell[][] =
    let vertex (struct (a, b, k)) = if k = 0 then [| (a, b); (a + 1, b); (a, b + 1) |] else [| (a + 1, b); (a + 1, b + 1); (a, b + 1) |]
    let fromV (v: (int * int)[]) = let a = v |> Array.map fst |> Array.min in let b = v |> Array.map snd |> Array.min in struct (a, b, (if (v |> Array.sumBy fst) - 3 * a = 2 then 1 else 0))
    let turn (c: Cell) = match lat with Tri -> c |> vertex |> Array.map (fun (a, b) -> (-b, a + b)) |> fromV | _ -> let struct (a, b, _) = c in struct (-b, a, 0)
    let flip (c: Cell) = match lat with Tri -> c |> vertex |> Array.map (fun (a, b) -> (b, a)) |> fromV | _ -> let struct (a, b, _) = c in struct (-a, b, 0)
    let norm (c: Cell[]) = let ma = c |> Array.map (fun (struct (a, _, _)) -> a) |> Array.min in let mb = c |> Array.map (fun (struct (_, b, _)) -> b) |> Array.min in c |> Array.map (fun (struct (a, b, k)) -> struct (a - ma, b - mb, k)) |> Array.sort
    [| for m in 0 .. 1 do let mutable c = (if m = 1 then Array.map flip s.Cells else s.Cells) in for _ in 1 .. (if lat = Tri then 6 else 4) do c <- Array.map turn c; yield norm c |] |> Array.distinct

let lerp a b (k: float) = a + (b - a) * k
let early = [| 1.0; 1.5; 1.4; 1.0; 0.5; 0.2; 0.0; 0.9; 0.0 |]
let late = [| 0.7; 1.0; 1.0; 0.9; 1.0; 1.0; 0.9; 0.7; 0.8 |]
let widths = [| [| 1.0; 1.5; 2.0; 2.0; 2.5; 2.0; 2.2; 2.0; 2.0 |]; [| 1.0; 1.5; 2.0; 2.0; 2.0; 2.5; 2.5; 2.5; 2.2 |] |]

/// one game; returns belts spilled and seconds taken
let play (rng: Random) (p: Panel) (orient: Cell[][][]) interval mercy =
    let lat, l = p.Lattice, (if p.Lattice = Tri then 0 else 1)
    let left = HashSet<Cell>(p.Cells)
    let k = min 1.0 (float p.Index / 14.0)
    let w = Array.map2 (fun a b -> lerp a b k) early late
    let total = Array.sum w
    let place (c0: Cell) (o: Cell[]) j : Cell[] option =
        let struct (a, b, q) = c0 in let struct (x, y, z) = o.[j]
        if q <> z then None else
        let r = o |> Array.map (fun (struct (u, v, t)) -> struct ((if lat = Rnd then ((u + a - x) % p.Sectors + p.Sectors) % p.Sectors else u + a - x), v + b - y, t))
        if r |> Array.forall left.Contains then Some r else None
    let pick () = let mutable t = rng.NextDouble() * total in let mutable i = 0 in (while i < 8 && t > w.[i] do t <- t - w.[i]; i <- i + 1); i
    let fits s tries = let keys = Seq.toArray left in seq { for _ in 1 .. tries do let o = orient.[s].[rng.Next orient.[s].Length] in yield place keys.[rng.Next keys.Length] o (rng.Next o.Length) } |> Seq.choose id
    let deal () = if rng.NextDouble() < mercy then (seq { for _ in 1 .. 14 -> pick () } |> Seq.tryFind (fun s -> not (Seq.isEmpty (fits s 8))) |> Option.defaultWith pick) else pick ()
    let tray = List<int>()
    let mutable now, next, busy, spills, grew = 0.0, 0.0, 1.5, 0, false
    while (left.Count > 0 || (p.Then.Length > 0 && not grew)) && now < 900.0 do
        if left.Count = 0 then grew <- true; left.UnionWith p.Then
        now <- now + 0.25
        if now >= next then
            next <- next + interval
            let load = tray |> Seq.sumBy (fun s -> widths.[l].[s] + 0.2)
            if load + 2.0 > 24.0 then spills <- spills + 1; tray.Clear()
            tray.Add(deal ())
        if now >= busy && tray.Count > 0 then
            let i = rng.Next tray.Count
            let late' = 1.0 - min 1.0 (float left.Count / 90.0)
            match fits tray.[i] 18 |> Seq.truncate 3 |> Seq.sortByDescending (Array.sumBy (fun c -> neighbours lat p.Sectors c |> List.sumBy (fun q -> if left.Contains q then 0 else 1))) |> Seq.tryHead with
            | Some r ->
                r |> Array.iter (left.Remove >> ignore); tray.RemoveAt i
                // an ordinary player: about two and a half seconds, longer near the end, and sometimes elsewhere entirely
                busy <- now + (1.75 + 1.1 * late' * late') * Math.Exp(0.42 * (rng.NextDouble() + rng.NextDouble() + rng.NextDouble() - 1.5)) + (if rng.NextDouble() < 0.05 then 3.5 else 0.0)
            | None -> busy <- now + 0.7; (if tray.Count > 6 && rng.NextDouble() < 0.35 then tray.RemoveAt i)
    struct (spills, now)

[<EntryPoint>]
let main _ =
    let panels, shapes = loadPanels (), loadShapes ()
    let connected (p: Panel) =
        let left = HashSet<Cell>(p.Cells) in let mutable parts = 0
        while left.Count > 0 do
            parts <- parts + 1
            let st = Stack<Cell>([ Seq.head left ]) in left.Remove(st.Peek()) |> ignore
            while st.Count > 0 do for q in neighbours p.Lattice p.Sectors (st.Pop()) do if left.Remove q then st.Push q
        parts
    let rows =
        panels |> Array.Parallel.map (fun p ->
            if p.Cells.Length = 0 then p, 2.4, 0.5, 0.12, 0.0, 0.0, 0 else
            let orient = shapes.[(if p.Lattice = Tri then 0 else 1)] |> Array.map (orientations p.Lattice)
            let k = float p.Index / 27.0
            let mercy = lerp 0.72 0.42 k
            let target = lerp 0.02 0.85 (k ** 1.3)            // belts an ordinary player spills on this panel
            let trial interval = let rng = Random(p.Index * 7919 + 13) in let r = Array.init 26 (fun _ -> play rng p orient interval mercy) in (r |> Array.averageBy (fun (struct (s, _)) -> float s)), (r |> Array.averageBy (fun (struct (_, t)) -> t))
            let mutable lo, hi = 1.2, 5.0
            for _ in 1 .. 8 do let mid = (lo + hi) / 2.0 in (if fst (trial mid) > target then lo <- mid else hi <- mid)
            let interval = min 3.9 hi
            let s, t = trial interval
            p, interval, mercy, lerp 0.18 0.12 k, s, t, connected p)
    use h = new StreamWriter(Path.Combine(root, "symbian/inc/balancedata.h"))
    h.Write("// generated by src/fsharp/Balance -- do not edit\n#ifndef __BALANCEDATA_H__\n#define __BALANCEDATA_H__\n\nstruct TBalance\n\t{\n\tTReal32 iInterval;\n\tTReal32 iMercy;\n\tTReal32 iSwirl;\n\t};\nconst TBalance KBalance[] =\n\t{\n")
    for (p, i, m, s, sp, t, parts) in rows do
        h.Write(sprintf "\t{ %.3ff, %.3ff, %.3ff },\n" i m s)
        printfn "%2d %-26s %-4A cells %3d+%-3d parts %d  every %.2fs mercy %.2f  -> spills %.2f, %3.0fs" p.Index p.Name p.Lattice p.Cells.Length p.Then.Length parts i m sp t
    h.Write("\t};\n\n#endif\t// __BALANCEDATA_H__\n")
    0
