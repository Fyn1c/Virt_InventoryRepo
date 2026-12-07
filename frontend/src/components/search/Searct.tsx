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
    <form onSubmit={handleSubmit} className="search-form">
      <input
        type="search"
        value={query}
        onChange={handleChange}
        placeholder="Поиск по наименованию..."
        aria-label="Поиск по наименованию"
      />
    </form>
  );
}