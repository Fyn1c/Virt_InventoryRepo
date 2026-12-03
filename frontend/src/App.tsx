import { useState, useEffect } from "react";
import {TableGootsRegister,type Goods,} from "./components/table_goots_register/TableGootsRegister";
import {Jornal,type Jornals,} from "./components/jornal/Jornal";
import { WriteDowns } from "./components/write_downs/WriteDowns";
import { Entrance } from "./components/entrance/Entrance";
import { Moving } from "./components/Moving/Moving";
import { Search } from "./components/search/Searct";
import {getProducts,getOperations,createMoving,createEntrance,createProduct,createWriteDown} from "./Api";

type Page = "register" | "journal";

type ActiveModal = "none" | "entrance" | "moving" | "write_downs";

function getUrlParams(): {
  search: string;
  page: Page;
} {
  const params = new URLSearchParams(window.location.search);

  return {
    search: params.get("search") ?? "",
    page: params.get("page") === "journal" ? "journal" : "register",
  };
}

export function App() {
  const [initialParams] = useState(getUrlParams);

  const [page, setPage] = useState<Page>(initialParams.page);
  const [search, setSearch] = useState(initialParams.search);

  const [activeModal, setActiveModal] =
    useState<ActiveModal>("none");

  const [goods, setGoods] = useState<Goods[]>([]);
  const [jornal, setJornal] = useState<Jornals[]>([]);

  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");

  async function refreshData(searchQuery: string = search) {
    const [updatedGoods, updatedJornal] = await Promise.all([
      getProducts(searchQuery),
      getOperations(),
    ]);

    setGoods(updatedGoods);
    setJornal(updatedJornal);
  }

  useEffect(() => {
    let cancelled = false;

    async function loadData() {
      try {
        setLoading(true);
        setError("");

        const [updatedGoods, updatedJornal] = await Promise.all([
          getProducts(search),
          getOperations(),
        ]);

        if (!cancelled) {
          setGoods(updatedGoods);
          setJornal(updatedJornal);
        }
      } catch (e) {
        console.error("Ошибка загрузки:", e);

        if (!cancelled) {
          setError("Не удалось загрузить данные с сервера");
        }
      } finally {
        if (!cancelled) {
          setLoading(false);
        }
      }
    }

    loadData();

    return () => {
      cancelled = true;
    };
  }, [search]);

  useEffect(() => {
    const params = new URLSearchParams();

    params.set("page", page);

    if (search.trim()) {
      params.set("search", search.trim());
    }

    const queryString = params.toString();

    window.history.replaceState(
      null,
      "",
      `${window.location.pathname}?${queryString}`
    );
  }, [page, search]);

  async function handleRefresh() {
    try {
      setError("");
      await refreshData(search);
    } catch (e) {
      console.error("Ошибка обновления данных:", e);
      setError("Операция выполнена, но не удалось обновить данные");
      throw e;
    }
  }

  if (loading) {
    return <div>Загрузка...</div>;
  }

  if (error) {
    return (
      <div style={{ padding: 20, color: "red" }}>
        {error}
        <button
          type="button"
          onClick={() => refreshData(search).catch(console.error)}
        >
          Повторить загрузку
        </button>
      </div>
    );
  }

  return (
    <div style={{ fontFamily: "Arial, sans-serif" }}>
      <Search
        onSearch={setSearch}
        initialValue={search}
      />

      <div className="App">
        <nav
          style={{
            display: "flex",
            gap: "12px",
            marginBottom: "16px",
          }}
        >
          <button
            type="button"
            onClick={() => setPage("register")}
          >
            Реестр товаров
          </button>

          <button
            type="button"
            onClick={() => setPage("journal")}
          >
            Журнал
          </button>

          <button
            type="button"
            onClick={() => setActiveModal("write_downs")}
          >
            Списание
          </button>

          <WriteDowns
            isOpen={activeModal === "write_downs"}
            goods={goods}
            onClose={() => setActiveModal("none")}
            onSubmit={async (productId, quantity) => {
              await createWriteDown(productId, quantity);
              await handleRefresh();
            }}
          />

          <button
            type="button"
            onClick={() => setActiveModal("entrance")}
          >
            Приход
          </button>

          <Entrance
            isOpen={activeModal === "entrance"}
            goods={goods}
            onClose={() => setActiveModal("none")}
            onSubmit={async (data) => {
              let id = data.productId;

              if (data.newProductName) {
                const newProduct = await createProduct(
                  data.newProductName
                );

                id = newProduct.id;
              }

              if (id === undefined) {
                throw new Error("Не выбран товар");
              }

              await createEntrance(id, data.quantity);
              await handleRefresh();
            }}
          />

          <button
            type="button"
            onClick={() => setActiveModal("moving")}
          >
            Перемещение
          </button>

          <Moving
            isOpen={activeModal === "moving"}
            goods={goods}
            onClose={() => setActiveModal("none")}
            onSubmit={async (productId, quantity, status) => {
              await createMoving(productId, quantity, status);
              await handleRefresh();
            }}
          />
        </nav>

        {page === "register" ? (
          <TableGootsRegister data={goods} />
        ) : (
          <Jornal data={jornal} />
        )}
      </div>
    </div>
  );
}

export default App;