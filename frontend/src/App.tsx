import warehouseImage from "./assets/warehouse.png";
import { useState, useEffect } from "react";
import { TableGootsRegister, type Goods } from "./components/table_goots_register/TableGootsRegister";
import { Jornal, type Jornals } from "./components/jornal/Jornal";
import { WriteDowns } from "./components/write_downs/WriteDowns";
import { Entrance } from "./components/entrance/Entrance";
import { Moving } from "./components/moving/moving";
import { Search } from "./components/search/Searct";
import { ProductCard } from "./components/product_card/ProductCard";
import {
  getProducts,
  getOperations,
  createMoving,
  createEntrance,
  createProduct,
  createWriteDown,
  deleteProduct
} from "./Api";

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

function LogoIcon() {
  return (
    <svg width="36" height="36" viewBox="0 0 36 36" fill="none" aria-hidden="true">
      <path d="M18 3 31 10v16L18 33 5 26V10L18 3Z" fill="#B8BDFF" stroke="#7C4DFF" strokeWidth="2" strokeLinejoin="round" />
      <path d="M5 10l13 7 13-7M18 17v16" stroke="#7C4DFF" strokeWidth="2" strokeLinejoin="round" />
    </svg>
  );
}


function WarehouseArt() {
  return (
    <svg
      viewBox="0 0 560 420"
      role="img"
      aria-label="Склад с коробками на конвейере"
    >
      {/* Фоновая фигура */}
      <path
        d="M120 300C60 210 120 90 250 70c120-18 270 20 280 150 8 100-60 110-130 100-60-8-90 30-150 20-60-8-100 0-130-40Z"
        fill="#B8BDFF"
      />

      {/* Стеллаж */}
      <g stroke="#0B0B1A" strokeWidth="6" strokeLinecap="round">
        <path d="M190 80v200M310 80v200M430 80v200" />
      </g>

      {/* Полки */}
      <g fill="none" stroke="#7C4DFF" strokeWidth="3">
        {[100, 140, 180, 220].map((y) => (
          <g key={y}>
            <rect x="205" y={y} width="90" height="30" rx="3" />
            <rect x="325" y={y} width="90" height="30" rx="3" />
          </g>
        ))}
      </g>

      {/* Конвейер */}
      <rect
        x="70"
        y="345"
        width="450"
        height="46"
        rx="23"
        fill="#0B0B1A"
        stroke="#B8BDFF"
        strokeWidth="3"
      />

      {/* Большая коробка */}

      {/* Левая грань */}
      <path
        d="M95 215 L145 235 L145 345 L95 315 Z"
        fill="#1B1B3A"
        stroke="#0B0B1A"
        strokeWidth="3"
        strokeLinejoin="round"
      />

      {/* Передняя грань */}
      <path
        d="M145 235 L265 210 L265 320 L145 345 Z"
        fill="#14142B"
        stroke="#0B0B1A"
        strokeWidth="3"
        strokeLinejoin="round"
      />

      {/* Верхняя грань */}
      <path
        d="M95 215 L215 190 L265 210 L145 235 Z"
        fill="#29294D"
      />

      {/* Фиолетовая наклейка */}
      <path
        d="M190 245 L225 238 L225 270 L190 277 Z"
        fill="#7C4DFF"
      />

      {/* Левая маленькая коробка — уменьшенная копия большой */}
      <g transform="translate(252.5 175) scale(0.5)">
        {/* Левая грань */}
        <path
          d="M95 215 L145 235 L145 345 L95 315 Z"
          fill="#1B1B3A"
          stroke="#0B0B1A"
          strokeWidth="6"
          strokeLinejoin="round"
        />

        {/* Передняя грань */}
        <path
          d="M145 235 L265 210 L265 320 L145 345 Z"
          fill="#14142B"
          stroke="#0B0B1A"
          strokeWidth="6"
          strokeLinejoin="round"
        />

        {/* Верхняя грань */}
        <path
          d="M95 215 L215 190 L265 210 L145 235 Z"
          fill="#29294D"
        />

        {/* Фиолетовая наклейка */}
        <path
          d="M190 245 L225 238 L225 270 L190 277 Z"
          fill="#7C4DFF"
        />
      </g>

      {/* Правая маленькая коробка*/}
      <g transform="translate(362.5 175) scale(0.5)">
        {/* Левая грань */}
        <path
          d="M95 215 L145 235 L145 345 L95 315 Z"
          fill="#1B1B3A"
          stroke="#0B0B1A"
          strokeWidth="6"
          strokeLinejoin="round"
        />

        {/* Передняя грань */}
        <path
          d="M145 235 L265 210 L265 320 L145 345 Z"
          fill="#14142B"
          stroke="#0B0B1A"
          strokeWidth="6"
          strokeLinejoin="round"
        />

        {/* Верхняя грань */}
        <path
          d="M95 215 L215 190 L265 210 L145 235 Z"
          fill="#29294D"
        />

        {/* Фиолетовая наклейка */}
        <path
          d="M190 245 L225 238 L225 270 L190 277 Z"
          fill="#7C4DFF"
        />
      </g>

      {/* Ролики конвейера */}
      {[100, 150, 200, 250, 300, 350, 400, 450, 495].map((x) => (
        <g key={x}>
          <circle cx={x} cy="368" r="9" fill="#fff" />
          <circle cx={x} cy="368" r="4" fill="#0B0B1A" />
        </g>
      ))}
    </svg>
  );
}

export function App() {
  const [initialParams] = useState(getUrlParams);

  const [page, setPage] = useState<Page>(initialParams.page);
  const [search, setSearch] = useState(initialParams.search);
  const [allGoods, setAllGoods] = useState<Goods[]>([]);
  const [activeModal, setActiveModal] = useState<ActiveModal>("none");

  const [goods, setGoods] = useState<Goods[]>([]);
  const [jornal, setJornal] = useState<Jornals[]>([]);

  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");

  const [selectedProductId, setSelectedProductId] =
  useState<number | null>(null);
  
  const refreshData = async (searchValue = search) => {
    const [products, operations, allProducts] = await Promise.all([
      getProducts(searchValue),
      getOperations(),
      getProducts(),
    ]);

    setGoods(products);
    setAllGoods(allProducts);
    setJornal(operations);
  };

  useEffect(() => {
    let cancelled = false;

    async function loadData() {
      try {
        setLoading(true);
        setError("");

        const [updatedGoods, updatedJornal, allProducts] = await Promise.all([
          getProducts(search),
          getOperations(),
          getProducts(),
        ]);

        if (!cancelled) {
          setGoods(updatedGoods);
          setJornal(updatedJornal);
          setAllGoods(allProducts);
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

    window.history.replaceState(
      null,
      "",
      `${window.location.pathname}?${params.toString()}`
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

  async function handleRetry() {
    try {
      setError("");
      await refreshData(search);
    } catch (e) {
      console.error("Ошибка загрузки:", e);
      setError("Не удалось загрузить данные с сервера");
    }
  }

  const matchedProductIds = new Set(
    goods.map((product) => product.id)
  );

  const filteredJornal = search.trim()
    ? jornal.filter((operation) =>
        matchedProductIds.has(operation.productId)
      )
    : jornal;
  return (
    <div className="app">
      <div className="container">
        <header className="topbar">
          <div className="logo">
            <LogoIcon />
            СкладУчёт
          </div>

          <nav className="tabs">
            <button
              type="button"
              className={`tab ${page === "register" ? "active" : ""}`}
              onClick={() => setPage("register")}
            >
              Реестр товаров
            </button>
            <button
              type="button"
              className={`tab ${page === "journal" ? "active" : ""}`}
              onClick={() => setPage("journal")}
            >
              Журнал
            </button>
          </nav>

          <div className="search-slot">
            <Search onSearch={setSearch} initialValue={search} />
          </div>
        </header>

        <section className="hero">
          <div>
            <h1>Склад Виртика</h1>
            <p>Контроль остатков, движение товаров и журнал операций в одном сервисе.</p>

            <div className="actions">
              <button type="button" onClick={() => setActiveModal("entrance")}>
                Приход
              </button>
              <button type="button" className="btn-light" onClick={() => setActiveModal("moving")}>
                Перемещение
              </button>
              <button type="button" className="btn-outline" onClick={() => setActiveModal("write_downs")}>
                Списание
              </button>
            </div>

            <div className="stats">
              <div className="stat">
                <b>{goods.length}</b>
                <span>товаров в реестре</span>
              </div>
              <div className="stat">
                <b>{jornal.length}</b>
                <span>операций в журнале</span>
              </div>
            </div>
          </div>

          <div className="hero-art">
            <WarehouseArt />
          </div>
        </section>

        <section className="panel">
          {loading ? (
            <div className="panel-msg">Загрузка...</div>
          ) : error ? (
            <div className="panel-msg error">
              {error}
              <button type="button" className="btn-outline" onClick={handleRetry}>
                Повторить загрузку
              </button>
            </div>
          ) : page === "register" ? (
            <TableGootsRegister 
              data={goods}
              onProductClick={setSelectedProductId}
            />
          ) : (
            <Jornal
                key={search}
                data={filteredJornal}
                goods={allGoods}
            />
          )}
        </section>
      </div>

      <WriteDowns
        isOpen={activeModal === "write_downs"}
        goods={allGoods}
        onClose={() => setActiveModal("none")}
        onSubmit={async (productId, quantity) => {
          await createWriteDown(productId, quantity);
          await handleRefresh();
        }}
      />

      <Entrance
        isOpen={activeModal === "entrance"}
        goods={allGoods}
        onClose={() => setActiveModal("none")}
        onSubmit={async (data) => {
          let id = data.productId;

          if (data.newProductName) {
            const newProduct = await createProduct(data.newProductName);
            id = newProduct.id;
          }

          if (id === undefined) {
            throw new Error("Не выбран товар");
          }

          await createEntrance(id, data.quantity);
          await handleRefresh();
        }}
      />

      <Moving
        isOpen={activeModal === "moving"}
        goods={allGoods}
        onClose={() => setActiveModal("none")}
        onSubmit={async (productId, quantity, status) => {
          await createMoving(productId, quantity, status);
          await handleRefresh();
        }}
      />
      <ProductCard
        productId={selectedProductId}
        onClose={() => setSelectedProductId(null)}
        onDelete={async (id) => {
        await deleteProduct(id);
        await handleRefresh();
        }}
      />
    </div>
  );
  
}
export default App;