/* Draws random trees after random changes and compares each with what its state asks for.
 * Components change alone or together, come, go, move by key, and sit in keyed groups,
 * memos, contexts, boundaries, or directly in another component. */
import {
  createContext,
  Fragment,
  memo,
  Suspense,
  useContext,
  useEffect,
  useState
} from "../index.c";
import { AppRegistry, renderApplication } from "../native.c";

let seed = 7;
const random = (below: number) => {
  seed = (seed * 16807) % 2147483647;
  return seed % below;
};
type Info = {
  kind: number;
  value: number;
  kids: number[];
  all: number[];
  group: boolean;
};
const infos: Info[] = [];
const update: (((n: number) => void) | null)[] = [];
const Theme = createContext(0);
let theme = 0;
let setTheme: (n: number) => void = () => {};
let mounted = 0;

const make = (depth: number): number => {
  const id = infos.length;
  const info: Info = {
    kind: random(7),
    value: random(100),
    kids: [],
    all: [],
    group: random(3) === 0
  };
  infos.push(info);
  update.push(null);
  if (depth < 5) {
    const count = 1 + random(4);
    for (let i = 0; i < count; i++) info.kids.push(make(depth + 1));
  }
  info.all = info.kids;
  return id;
};
const root = make(0);

const useNode = (id: number) => {
  const [, change] = useState(0);
  update[id] = change;
  useEffect(() => {
    mounted++;
    return () => {
      mounted--;
      update[id] = null;
    };
  }, []);
  return infos[id];
};
const children = (info: Info) =>
  info.kids.map((id) =>
    info.group ? (
      <Fragment key={"g" + id}>
        <b>{id}</b>
        <Item id={id} />
      </Fragment>
    ) : (
      <Item key={id} id={id} />
    )
  );
const Plain = ({ id }: { id: number }) => {
  const info = useNode(id);
  return (
    <div>
      {info.value}
      {children(info)}
    </div>
  );
};
const Kept = memo(Plain);
const Themed = ({ id }: { id: number }) => {
  const info = useNode(id);
  return (
    <p>
      {useContext(Theme)}:{info.value}
      {children(info)}
    </p>
  );
};
const Bare = ({ id }: { id: number }) => {
  const info = useNode(id);
  return info.kids.length ? <Item id={info.kids[0]} /> : null;
};
const Listed = ({ id }: { id: number }) => <>{children(useNode(id))}</>;
const Maybe = ({ id }: { id: number }) => {
  const info = useNode(id);
  return info.value % 2 ? (
    <i>
      <Bounded info={info} />
    </i>
  ) : null;
};
const Bounded = ({ info }: { info: Info }) => (
  <Suspense fallback={<u>waits</u>}>{children(info)}</Suspense>
);
const Item = ({ id }: { id: number }) => {
  const kind = infos[id].kind;
  if (kind === 1) return <Kept id={id} />;
  if (kind === 2) return <Themed id={id} />;
  if (kind === 3) return <Bare id={id} />;
  if (kind === 4) return <Listed id={id} />;
  if (kind === 5) return <Maybe id={id} />;
  return <Plain id={id} />;
};
const App = () => {
  const [value, change] = useState(0);
  setTheme = change;
  return (
    <Theme.Provider value={value}>
      <Item id={root} />
    </Theme.Provider>
  );
};

let alive = 0;
const wanted = (id: number): string => {
  const { kind, value, kids, group } = infos[id];
  alive++;
  const inner = (list: number[]) =>
    list.map((kid) => (group ? "<b>" + kid + "</b>" : "") + wanted(kid)).join("");
  if (kind === 2) return "<p>" + theme + ":" + value + inner(kids) + "</p>";
  if (kind === 3) return kids.length ? wanted(kids[0]) : "";
  if (kind === 4) return inner(kids);
  if (kind === 5) return value % 2 ? "<i>" + inner(kids) + "</i>" : "";
  return "<div>" + value + inner(kids) + "</div>";
};
const seen = (it: any): string => {
  if (typeof it === "function") return seen(it());
  if (Array.isArray(it)) return it.map(seen).join("");
  if (it === null || it === undefined || typeof it === "boolean") return "";
  if (typeof it !== "object") return String(it);
  return "<" + it.tag + ">" + seen(it.children) + "</" + it.tag + ">";
};

AppRegistry.registerComponent("random", () => App);
AppRegistry.runApplication("random", { rootTag: 1 });
const inside = (text: string) =>
  text.slice(text.indexOf(">") + 1, text.lastIndexOf("<"));
const STEPS = 3000;
let step = 0;
let drawnComponents = 0;
let wrong = 0;
const check = () => {
  const drawn = seen(renderApplication(1));
  alive = 0;
  const right = wanted(root);
  drawnComponents += alive;
  /* The application's own view is around it. */
  if (inside(drawn) !== right || mounted !== alive) {
    wrong++;
    console.log("step " + step + ", mounted " + mounted + " of " + alive);
    console.log(drawn.slice(0, 600));
    console.log(right.slice(0, 600));
  }
};
const turn = () => {
  for (let burst = 0; burst < 100 && step < STEPS && !wrong; burst++, step++) {
    const changes = 1 + random(3);
    for (let i = 0; i < changes; i++) {
      const id = random(infos.length);
      const info = infos[id];
      const what = random(8);
      if (what === 0 && info.kids.length > 1) {
        info.kids = [...info.kids.slice(1), info.kids[0]];
      } else if (what === 1 && info.kids.length > 1) {
        info.kids = info.kids.slice(1);
      } else if (what === 2) {
        info.kids = info.all;
      } else {
        info.value++;
      }
      update[id]?.(step + 1);
    }
    if (random(20) === 0) setTheme((theme = step + 1));
    check();
  }
  if (step < STEPS && !wrong) setTimeout(turn, 0);
  else
    console.log(
      wrong
        ? "WRONG"
        : "right " +
            STEPS +
            " times, " +
            Math.round(drawnComponents / STEPS) +
            " components each"
    );
};
check();
turn();

/* No window: this program only prints. */
export {};
