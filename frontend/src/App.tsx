
import warehouseImage from "./assets/warehouse.png";
import { useState, useEffect } from "react";

import {
  TableGootsRegister,
  type Goods,
} from "./components/table_goots_register/TableGootsRegister";

import {
  Jornal,
  type Jornals,
} from "./components/jornal/Jornal";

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
  deleteProduct,
  downloadOperationsCsv,
} from "./Api";

type Page = "register" | "journal";

type ActiveModal =
  | "none"
  | "entrance"
  | "moving"
  | "write_downs";

// Получение параметров из URL
function getUrlParams(): {
  search: string;
  page: Page;
} {
  const params = new URLSearchParams(window.location.search);

  return {
    search: params.get("search") ?? "",
    page:
      params.get("page") === "journal"
        ? "journal"
        : "register",
  };
}

// Иконка логотипа
function LogoIcon() {
  return (
    <svg
      width="36"
      height="36"
      viewBox="0 0 36 36"
      fill="none"
      aria-hidden="true"
    >
      <path
        d="M18 3 31 10v16L18 33 5 26V10L18 3Z"
        fill="#C4DAE8"
        stroke="#432F2E"
        strokeWidth="2"
        strokeLinejoin="round"
      />

      <path
        d="M5 10l13 7 13-7M18 17v16"
        stroke="#432F2E"
        strokeWidth="2"
        strokeLinejoin="round"
      />
    </svg>
  );
}

export function App() {
  // Начальные параметры
  const [initialParams] = useState(getUrlParams);

  const [page, setPage] = useState<Page>(initialParams.page);
  const [search, setSearch] = useState(initialParams.search);

  // Состояние экспорта CSV
  const [exporting, setExporting] = useState(false);
  const [exportError, setExportError] = useState("");

  // Состояние товаров и журнала
  const [goods, setGoods] = useState<Goods[]>([]);
  const [allGoods, setAllGoods] = useState<Goods[]>([]);
  const [jornal, setJornal] = useState<Jornals[]>([]);

  // Состояние приложения
  const [activeModal, setActiveModal] =
    useState<ActiveModal>("none");

  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");

  const [selectedProductId, setSelectedProductId] =
    useState<number | null>(null);

  // Обновление данных
  const refreshData = async (searchValue = search) => {
    const [products, operations, allProducts] =
      await Promise.all([
        getProducts(searchValue),
        getOperations(),
        getProducts(),
      ]);

    setGoods(products);
    setAllGoods(allProducts);
    setJornal(operations);
  };

  // Первоначальная загрузка и поиск
  useEffect(() => {
    let cancelled = false;

    async function loadData() {
      try {
        setLoading(true);
        setError("");

        const [
          updatedGoods,
          updatedJornal,
          allProducts,
        ] = await Promise.all([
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

  // Синхронизация поиска и страницы с URL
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

  // Обновление после операций
  async function handleRefresh() {
    try {
      setError("");
      await refreshData(search);
    } catch (e) {
      console.error("Ошибка обновления данных:", e);
      setError(
        "Операция выполнена, но не удалось обновить данные"
      );
      throw e;
    }
  }

  // Повторная загрузка
  async function handleRetry() {
    try {
      setError("");
      await refreshData(search);
    } catch (e) {
      console.error("Ошибка загрузки:", e);
      setError("Не удалось загрузить данные с сервера");
    }
  }

  // Экспорт журнала в CSV
  async function handleExport() {
    try {
      setExporting(true);
      setExportError("");

      await downloadOperationsCsv(
        "/api/operations/export"
      );
    } catch (e) {
      console.error("Ошибка экспорта:", e);

      setExportError(
        e instanceof Error
          ? e.message
          : "Не удалось скачать CSV-файл"
      );
    } finally {
      setExporting(false);
    }
  }

  // ID товаров, найденных поиском
  const matchedProductIds = new Set(
    goods.map((product) => product.id)
  );

  // Фильтрация журнала по найденным товарам
  const filteredJornal = search.trim()
    ? jornal.filter((operation) =>
        matchedProductIds.has(operation.productId)
      )
    : jornal;

  return (
    <div className="app">
      <div className="container">

        {/* Шапка */}
        <header className="topbar">
          <div className="logo">
            <LogoIcon />
            СкладУчёт
          </div>

          <nav className="tabs">
            <button
              type="button"
              className={`tab ${
                page === "register" ? "active" : ""
              }`}
              onClick={() => setPage("register")}
            >
              Реестр товаров
            </button>

            <button
              type="button"
              className={`tab ${
                page === "journal" ? "active" : ""
              }`}
              onClick={() => setPage("journal")}
            >
              Журнал
            </button>
          </nav>

          <div className="search-slot">
            <Search
              onSearch={setSearch}
              initialValue={search}
            />
          </div>
        </header>

        {/* Главный экран */}
        <section className="hero">
          <div>
            <h1>Склад Виртика</h1>

            <p>
              Контроль остатков, движение товаров
              и журнал операций в одном сервисе.
            </p>

            <div className="actions">
              <button
                type="button"
                onClick={() => setActiveModal("entrance")}
              >
                Приход
              </button>

              <button
                type="button"
                className="btn-light"
                onClick={() => setActiveModal("moving")}
              >
                Перемещение
              </button>

              <button
                type="button"
                className="btn-outline"
                onClick={() => setActiveModal("write_downs")}
              >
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

          {/* Изображение склада */}
          <div className="hero-art">
            <img
              src={warehouseImage}
              alt="Иллюстрация склада"
            />
          </div>
        </section>

        {/* Кнопка экспорта */}
        {page === "journal" && (
          <div className="export-actions">
            <button
              type="button"
              className="btn-outline"
              onClick={handleExport}
              disabled={exporting}
            >
              {exporting
                ? "Подготовка файла..."
                : "↓ Экспорт в CSV"}
            </button>

            {exportError && (
              <span className="form-error">
                {exportError}
              </span>
            )}
          </div>
        )}

        {/* Реестр товаров или журнал */}
        <section className="panel">
          {loading ? (
            <div className="panel-msg">
              Загрузка...
            </div>
          ) : error ? (
            <div className="panel-msg error">
              {error}

              <button
                type="button"
                className="btn-outline"
                onClick={handleRetry}
              >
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

      {/* Форма списания */}
      <WriteDowns
        isOpen={activeModal === "write_downs"}
        goods={allGoods}
        onClose={() => setActiveModal("none")}
        onSubmit={async (productId, quantity) => {
          await createWriteDown(productId, quantity);
          await handleRefresh();
        }}
      />

      {/* Форма прихода */}
      <Entrance
        isOpen={activeModal === "entrance"}
        goods={allGoods}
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

      {/* Форма перемещения */}
      <Moving
        isOpen={activeModal === "moving"}
        goods={allGoods}
        onClose={() => setActiveModal("none")}
        onSubmit={async (productId, quantity, status) => {
          await createMoving(productId, quantity, status);
          await handleRefresh();
        }}
      />

      {/* Карточка товара и удаление */}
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
