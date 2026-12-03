
import { useState, type FormEvent, type ChangeEvent } from "react";

interface SearchProps {
  onSearch: (query: string) => void;
  initialValue?: string;
}

export function Search({ onSearch, initialValue = "" }: SearchProps) {
  const [query, setQuery] = useState(initialValue);

  const handleChange = (e: ChangeEvent<HTMLInputElement>) => {
    const value = e.target.value;
    setQuery(value);
    onSearch(value);
  };

  const handleSubmit = (e: FormEvent) => {
    e.preventDefault();
    onSearch(query);
  };

  return (
    <header
      style={{
        display: "flex",
        alignItems: "center",
        justifyContent: "space-between",
        gap: 16,
        padding: "12px 20px",
        borderBottom: "1px solid #eee",
      }}
    >
      <h3 style={{ margin: 0 }}>Склад</h3>

      <form onSubmit={handleSubmit}>
        <input
          type="text"
          value={query}
          onChange={handleChange}
          placeholder="Поиск по наименованию..."
        />
      </form>
    </header>
  );
}